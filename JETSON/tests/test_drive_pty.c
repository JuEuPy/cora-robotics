#include "protocol/message_payload.h"
#include "protocol/protocol_frame.h"

#include <errno.h>
#include <poll.h>
#include <pty.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>

#define COMMAND_SEQ 7U
#define STATUS_SEQ 42U
#define IO_TIMEOUT_MS 1000
#define RESPONSE_TIMEOUT_MS 50
#define MAX_RETRIES 3U

typedef enum
{
    RECEIVE_OK,
    RECEIVE_TIMEOUT,
    RECEIVE_ERROR
} ReceiveResult;

static bool ConfigurePort(int port)
{
    struct termios settings;
    if (tcgetattr(port, &settings) != 0)
    {
        return false;
    }
    cfmakeraw(&settings);
    settings.c_cflag &= (tcflag_t)~(CSTOPB | CRTSCTS);
    settings.c_cflag |= CLOCAL | CREAD;
    return cfsetispeed(&settings, B115200) == 0 && cfsetospeed(&settings, B115200) == 0 &&
           tcsetattr(port, TCSANOW, &settings) == 0;
}

static bool SendMessage(int port, const ProtocolMessage *message, uint8_t seq)
{
    uint8_t bytes[MAX_PROTOCOL_FRAME_BYTES];
    size_t length = 0;
    if (!EncodeProtocolFrame(message, seq, bytes, sizeof(bytes), &length))
    {
        return false;
    }
    size_t offset = 0;
    while (offset < length)
    {
        ssize_t count = write(port, bytes + offset, length - offset);
        if (count < 0 && errno == EINTR)
        {
            continue;
        }
        if (count <= 0)
        {
            return false;
        }
        offset += (size_t)count;
    }
    return true;
}

static void CaptureFrame(const ReceivedFrame *frame, void *context)
{
    ReceivedFrame *received = context;
    *received = *frame;
}

static bool ReadClockMs(uint32_t *nowMs)
{
    struct timespec now;
    if (clock_gettime(CLOCK_MONOTONIC, &now) != 0)
    {
        return false;
    }
    *nowMs = (uint32_t)now.tv_sec * 1000U + (uint32_t)(now.tv_nsec / 1000000L);
    return true;
}

static ReceiveResult ReceiveMessage(int port, MessageType type, uint32_t timeoutMs, uint8_t *seq, ProtocolMessage *message)
{
    FrameReceiver receiver = {0};
    ReceivedFrame received = {0};
    struct pollfd descriptor = {.fd = port, .events = POLLIN};
    /* 작은 버퍼로 읽어 두 방향 모두 여러 read에 걸쳐 프레임을 조립한다. */
    uint8_t chunk[5];
    uint32_t startMs;
    if (!ReadClockMs(&startMs))
    {
        return RECEIVE_ERROR;
    }
    while (received.type == 0)
    {
        uint32_t nowMs;
        if (!ReadClockMs(&nowMs))
        {
            return RECEIVE_ERROR;
        }
        uint32_t elapsedMs = nowMs - startMs;
        if (elapsedMs >= timeoutMs)
        {
            return RECEIVE_TIMEOUT;
        }
        int ready = poll(&descriptor, 1, (int)(timeoutMs - elapsedMs));
        if (ready < 0 && errno == EINTR)
        {
            continue;
        }
        if (ready == 0)
        {
            return RECEIVE_TIMEOUT;
        }
        if (ready < 0 || !(descriptor.revents & POLLIN))
        {
            return RECEIVE_ERROR;
        }
        ssize_t count = read(port, chunk, sizeof(chunk));
        if (count < 0 && errno == EINTR)
        {
            continue;
        }
        if (count <= 0 || !ReadClockMs(&nowMs))
        {
            return RECEIVE_ERROR;
        }
        if (!ReceiveFrameBytes(&receiver, chunk, (size_t)count, nowMs, CaptureFrame, &received))
        {
            return RECEIVE_ERROR;
        }
    }
    if (received.type != type || !DecodeMessagePayload(received.type, received.payload, received.payloadLen, message))
    {
        return RECEIVE_ERROR;
    }
    *seq = received.seq;
    return RECEIVE_OK;
}

static bool RunMockStm32(int port)
{
    ProtocolMessage command;
    uint8_t seq;
    if (ReceiveMessage(port, MESSAGE_DRIVE_COMMAND, IO_TIMEOUT_MS, &seq, &command) != RECEIVE_OK || seq != COMMAND_SEQ)
    {
        return false;
    }
    const DriveCommand *drive = &command.fields.driveCommand;
    if (drive->speedMmps != 200 || drive->angularVelMradps != -100)
    {
        return false;
    }
    printf("STM32 RX 0x21 SEQ=%u v=%d mm/s omega=%d mrad/s\n",
           COMMAND_SEQ, drive->speedMmps, drive->angularVelMradps);
    /* 속도는 수신 명령에서 가져오고 위치와 방향은 모의 센서값을 사용한다. */
    ProtocolMessage status = {.type = MESSAGE_DRIVE_STATUS,
                              .fields.driveStatus = {.speedMmps = drive->speedMmps,
                                                     .angularVelMradps = drive->angularVelMradps,
                                                     .xMm = 1500, .yMm = -20, .headingMrad = 157}};
    return SendMessage(port, &status, STATUS_SEQ);
}

static bool RunJetson(int port)
{
    const ProtocolMessage command = {.type = MESSAGE_DRIVE_COMMAND, .fields.driveCommand = {200, -100}};
    ProtocolMessage status;
    uint8_t seq;
    if (!SendMessage(port, &command, COMMAND_SEQ) ||
        ReceiveMessage(port, MESSAGE_DRIVE_STATUS, IO_TIMEOUT_MS, &seq, &status) != RECEIVE_OK || seq != STATUS_SEQ)
    {
        return false;
    }
    const DriveStatus *drive = &status.fields.driveStatus;
    printf("Jetson RX 0xA1 SEQ=%u v=%d mm/s omega=%d mrad/s x=%d mm y=%d mm heading=%d mrad\n",
           STATUS_SEQ, drive->speedMmps, drive->angularVelMradps, drive->xMm, drive->yMm, drive->headingMrad);
    return drive->speedMmps == 200 && drive->angularVelMradps == -100 &&
           drive->xMm == 1500 && drive->yMm == -20 && drive->headingMrad == 157;
}

static bool RunModeMock(int port)
{
    ProtocolMessage cached = {.type = MESSAGE_COMMAND_RESPONSE};
    bool hasResponse = false;
    bool running = false; /* 모의 장치의 초기 상태는 대기. */
    unsigned executions = 0;
    for (unsigned received = 1; received <= 2; ++received)
    {
        ProtocolMessage command;
        uint8_t seq;
        if (ReceiveMessage(port, MESSAGE_MODE_COMMAND, IO_TIMEOUT_MS, &seq, &command) != RECEIVE_OK ||
            command.fields.modeCommand.request != 4)
        {
            return false;
        }
        CommandResponse *response = &cached.fields.commandResponse;
        if (!hasResponse || response->commandSeq != seq)
        {
            ++executions;
            response->commandSeq = seq;
            response->commandType = (uint8_t)command.type;
            response->result = running ? 6U : 0U;
            running = true;
            hasResponse = true;
        }
        printf("STM32 RX 0x11 SEQ=%u received=%u executions=%u\n", (unsigned)seq, received, executions);
        if (received == 1)
        {
            puts("STM32 dropped first 0x9F after caching result");
            continue;
        }
        if (!SendMessage(port, &cached, STATUS_SEQ + 1U))
        {
            return false;
        }
    }
    return executions == 1 && running;
}

static bool RunModeJetson(int port)
{
    const ProtocolMessage command = {.type = MESSAGE_MODE_COMMAND, .fields.modeCommand.request = 4};
    for (unsigned attempt = 0; attempt <= MAX_RETRIES; ++attempt)
    {
        if (!SendMessage(port, &command, COMMAND_SEQ))
        {
            return false;
        }
        ProtocolMessage reply;
        uint8_t seq;
        ReceiveResult result = ReceiveMessage(port, MESSAGE_COMMAND_RESPONSE, RESPONSE_TIMEOUT_MS, &seq, &reply);
        if (result == RECEIVE_TIMEOUT)
        {
            printf("Jetson 0x11 SEQ=%u response timeout (%u ms)\n", COMMAND_SEQ, (unsigned)RESPONSE_TIMEOUT_MS);
            continue;
        }
        if (result != RECEIVE_OK)
        {
            return false;
        }
        const CommandResponse *response = &reply.fields.commandResponse;
        printf("Jetson RX 0x9F SEQ=%u refType=0x%02X refSeq=%u result=%u transmissions=%u\n",
               (unsigned)seq, (unsigned)response->commandType, (unsigned)response->commandSeq,
               (unsigned)response->result, attempt + 1U);
        return attempt == 1 && response->commandType == MESSAGE_MODE_COMMAND &&
               response->commandSeq == COMMAND_SEQ && response->result == 0;
    }
    return false;
}

int main(int argc, char **argv)
{
    bool modeRetry = argc == 2 && strcmp(argv[1], "mode-retry") == 0;
    if (argc != 1 && !modeRetry)
    {
        return EXIT_FAILURE;
    }
    int master;
    int slave;
    if (openpty(&master, &slave, NULL, NULL, NULL) != 0 || !ConfigurePort(slave))
    {
        perror("PTY setup");
        return EXIT_FAILURE;
    }
    pid_t child = fork();
    if (child < 0)
    {
        perror("fork");
        return EXIT_FAILURE;
    }
    if (child == 0)
    {
        close(master);
        bool success = modeRetry ? RunModeMock(slave) : RunMockStm32(slave);
        if (!success)
        {
            fputs("Mock STM32 exchange failed\n", stderr);
        }
        close(slave);
        fflush(stdout);
        _exit(success ? EXIT_SUCCESS : EXIT_FAILURE);
    }

    close(slave);
    bool success = modeRetry ? RunModeJetson(master) : RunJetson(master);
    close(master);
    if (!success)
    {
        fputs("Jetson exchange failed\n", stderr);
    }
    int childStatus;
    pid_t result;
    do
    {
        result = waitpid(child, &childStatus, 0);
    } while (result < 0 && errno == EINTR);
    return success && result == child && WIFEXITED(childStatus) && WEXITSTATUS(childStatus) == 0
               ? EXIT_SUCCESS : EXIT_FAILURE;
}
