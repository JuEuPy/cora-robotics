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
#define MODE_REQUEST_ESTOP 1U
#define MODE_REQUEST_START 4U

typedef struct ModeScenarioTag
{
    uint8_t request;
    unsigned droppedResponses;
    unsigned expectedTransmissions;
    bool expectTimeout;
} ModeScenario;

typedef enum
{
    RECEIVE_OK,
    RECEIVE_TIMEOUT,
    RECEIVE_ERROR
} ReceiveResult;

typedef enum
{
    MODE_ACKNOWLEDGED,
    MODE_COMM_TIMEOUT,
    MODE_EXCHANGE_ERROR
} ModeResult;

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

static bool RunModeMock(int port, const ModeScenario *scenario)
{
    ProtocolMessage cached = {.type = MESSAGE_COMMAND_RESPONSE};
    bool hasResponse = false;
    /* 비상정지는 실행 중에, 시작 명령은 대기 중에 시험한다. */
    bool isRunning = scenario->request == MODE_REQUEST_ESTOP;
    bool isEStopActive = false;
    unsigned executions = 0;
    for (unsigned received = 1; received <= scenario->expectedTransmissions; ++received)
    {
        ProtocolMessage command;
        uint8_t seq;
        if (ReceiveMessage(port, MESSAGE_MODE_COMMAND, IO_TIMEOUT_MS, &seq, &command) != RECEIVE_OK ||
            seq != COMMAND_SEQ || command.fields.modeCommand.request != scenario->request)
        {
            return false;
        }
        CommandResponse *response = &cached.fields.commandResponse;
        if (!hasResponse || response->commandSeq != seq)
        {
            ++executions;
            response->commandSeq = seq;
            response->commandType = (uint8_t)command.type;
            isEStopActive = command.fields.modeCommand.request == MODE_REQUEST_ESTOP;
            response->result = (!isEStopActive && isRunning) ? 6U : 0U;
            isRunning = !isEStopActive;
            hasResponse = true;
        }
        printf("STM32 RX 0x11 request=%u SEQ=%u received=%u executions=%u\n",
               (unsigned)scenario->request, (unsigned)seq, received, executions);
        if (received <= scenario->droppedResponses)
        {
            puts("STM32 dropped 0x9F");
            continue;
        }
        if (!SendMessage(port, &cached, STATUS_SEQ + 1U))
        {
            return false;
        }
    }
    if (scenario->expectTimeout || isEStopActive)
    {
        /* 마지막 응답 대기 이후까지 PTY를 열어 두고 초과 송신도 검사한다. */
        struct pollfd descriptor = {.fd = port, .events = POLLIN};
        int ready;
        do
        {
            ready = poll(&descriptor, 1, 2 * RESPONSE_TIMEOUT_MS);
        } while (ready < 0 && errno == EINTR);
        if (ready != 0)
        {
            fputs("Unexpected PTY activity after final mode command\n", stderr);
            return false;
        }
    }
    return executions == 1 && (scenario->request == MODE_REQUEST_ESTOP ? isEStopActive && !isRunning : isRunning);
}

static ModeResult SendModeCommand(int port, uint8_t request, unsigned *transmissions)
{
    const ProtocolMessage command = {.type = MESSAGE_MODE_COMMAND, .fields.modeCommand.request = request};
    while (request == MODE_REQUEST_ESTOP || *transmissions <= MAX_RETRIES)
    {
        if (!SendMessage(port, &command, COMMAND_SEQ))
        {
            return MODE_EXCHANGE_ERROR;
        }
        ++*transmissions;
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
            return MODE_EXCHANGE_ERROR;
        }
        const CommandResponse *response = &reply.fields.commandResponse;
        printf("Jetson RX 0x9F SEQ=%u refType=0x%02X refSeq=%u result=%u transmissions=%u\n",
               (unsigned)seq, (unsigned)response->commandType, (unsigned)response->commandSeq,
               (unsigned)response->result, *transmissions);
        if (response->commandType == MESSAGE_MODE_COMMAND && response->commandSeq == COMMAND_SEQ && response->result == 0)
        {
            return MODE_ACKNOWLEDGED;
        }
        return MODE_EXCHANGE_ERROR;
    }
    return MODE_COMM_TIMEOUT;
}

static bool RunModeJetson(int port, const ModeScenario *scenario)
{
    unsigned transmissions = 0;
    ModeResult result = SendModeCommand(port, scenario->request, &transmissions);
    if (scenario->expectTimeout)
    {
        if (result != MODE_COMM_TIMEOUT || transmissions != scenario->expectedTransmissions)
        {
            return false;
        }
        printf("Jetson communication timeout: transmissions=%u retries=%u\n", transmissions, transmissions - 1U);
        return true;
    }
    return result == MODE_ACKNOWLEDGED && transmissions == scenario->expectedTransmissions;
}

int main(int argc, char **argv)
{
    ModeScenario scenario = {.request = MODE_REQUEST_START, .droppedResponses = 1, .expectedTransmissions = 2};
    bool testMode = argc == 2;
    if (testMode && strcmp(argv[1], "estop-retry") == 0)
    {
        scenario = (ModeScenario){MODE_REQUEST_ESTOP, 4, 5, false};
    }
    else if (testMode && strcmp(argv[1], "mode-timeout") == 0)
    {
        scenario = (ModeScenario){MODE_REQUEST_START, 4, 4, true};
    }
    else if (argc != 1 && !(testMode && strcmp(argv[1], "mode-retry") == 0))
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
        bool success = testMode ? RunModeMock(slave, &scenario) : RunMockStm32(slave);
        if (!success)
        {
            fputs("Mock STM32 exchange failed\n", stderr);
        }
        close(slave);
        fflush(stdout);
        _exit(success ? EXIT_SUCCESS : EXIT_FAILURE);
    }

    close(slave);
    bool success = testMode ? RunModeJetson(master, &scenario) : RunJetson(master);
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
    close(master);
    return success && result == child && WIFEXITED(childStatus) && WEXITSTATUS(childStatus) == 0
               ? EXIT_SUCCESS : EXIT_FAILURE;
}
