#include "protocol/message_payload.h"
#include "protocol/protocol_frame.h"

#include <errno.h>
#include <poll.h>
#include <pty.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>

#define COMMAND_SEQ 7U
#define STATUS_SEQ 42U
#define IO_TIMEOUT_MS 1000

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

static bool ReceiveMessage(int port, MessageType type, uint8_t seq, ProtocolMessage *message)
{
    FrameReceiver receiver = {0};
    ReceivedFrame received = {0};
    struct pollfd descriptor = {.fd = port, .events = POLLIN};
    /* 작은 버퍼로 읽어 두 방향 모두 여러 read에 걸쳐 프레임을 조립한다. */
    uint8_t chunk[5];
    while (received.type == 0)
    {
        int ready = poll(&descriptor, 1, IO_TIMEOUT_MS);
        if (ready < 0 && errno == EINTR)
        {
            continue;
        }
        if (ready <= 0 || !(descriptor.revents & POLLIN))
        {
            return false;
        }
        ssize_t count = read(port, chunk, sizeof(chunk));
        if (count < 0 && errno == EINTR)
        {
            continue;
        }
        struct timespec now;
        if (count <= 0 || clock_gettime(CLOCK_MONOTONIC, &now) != 0)
        {
            return false;
        }
        uint32_t nowMs = (uint32_t)now.tv_sec * 1000U + (uint32_t)(now.tv_nsec / 1000000L);
        if (!ReceiveFrameBytes(&receiver, chunk, (size_t)count, nowMs, CaptureFrame, &received))
        {
            return false;
        }
    }
    return received.type == type && received.seq == seq &&
           DecodeMessagePayload(received.type, received.payload, received.payloadLen, message);
}

static bool RunMockStm32(int port)
{
    ProtocolMessage command;
    if (!ReceiveMessage(port, MESSAGE_DRIVE_COMMAND, COMMAND_SEQ, &command))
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
    if (!SendMessage(port, &command, COMMAND_SEQ) ||
        !ReceiveMessage(port, MESSAGE_DRIVE_STATUS, STATUS_SEQ, &status))
    {
        return false;
    }
    const DriveStatus *drive = &status.fields.driveStatus;
    printf("Jetson RX 0xA1 SEQ=%u v=%d mm/s omega=%d mrad/s x=%d mm y=%d mm heading=%d mrad\n",
           STATUS_SEQ, drive->speedMmps, drive->angularVelMradps, drive->xMm, drive->yMm, drive->headingMrad);
    return drive->speedMmps == 200 && drive->angularVelMradps == -100 &&
           drive->xMm == 1500 && drive->yMm == -20 && drive->headingMrad == 157;
}

int main(void)
{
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
        bool success = RunMockStm32(slave);
        if (!success)
        {
            fputs("Mock STM32 command receive or status send failed\n", stderr);
        }
        close(slave);
        fflush(stdout);
        _exit(success ? EXIT_SUCCESS : EXIT_FAILURE);
    }

    close(slave);
    bool success = RunJetson(master);
    close(master);
    if (!success)
    {
        fputs("Jetson command send or status verification failed\n", stderr);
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
