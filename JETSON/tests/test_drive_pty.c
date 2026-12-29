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
    bool wrapSequence;
    bool mixReports;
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

typedef struct TestPortTag
{
    int fd;
    FrameReceiver receiver;
    ReceivedFrame frame;
    uint8_t chunk[32];
    size_t next;
    size_t length;
    uint32_t readMs;
    unsigned statusCount;
    SystemStatus lastStatus;
} TestPort;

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

static bool SendMessage(TestPort *port, const ProtocolMessage *message, uint8_t seq)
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
        ssize_t count = write(port->fd, bytes + offset, length - offset);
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

/* 링크가 소유하는 읽기 버퍼와 파서 상태는 메시지 반환 후에도 유지한다. */
static ReceiveResult ReadMessage(TestPort *port, uint32_t startMs, uint32_t timeoutMs,
                                 uint8_t *seq, ProtocolMessage *message)
{
    struct pollfd descriptor = {.fd = port->fd, .events = POLLIN};
    port->frame.type = 0;
    while (port->frame.type == 0)
    {
        if (port->next == port->length)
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
            ssize_t count = read(port->fd, port->chunk, sizeof(port->chunk));
            if (count < 0 && errno == EINTR)
            {
                continue;
            }
            if (count <= 0 || !ReadClockMs(&port->readMs))
            {
                return RECEIVE_ERROR;
            }
            port->next = 0;
            port->length = (size_t)count;
        }
        if (!ReceiveFrameBytes(&port->receiver, &port->chunk[port->next++], 1, port->readMs, CaptureFrame, &port->frame))
        {
            return RECEIVE_ERROR;
        }
    }
    *seq = port->frame.seq;
    return DecodeMessagePayload(port->frame.type, port->frame.payload, port->frame.payloadLen, message)
               ? RECEIVE_OK : RECEIVE_ERROR;
}

static ReceiveResult ReceiveMessage(TestPort *port, MessageType type, uint32_t timeoutMs, uint8_t *seq, ProtocolMessage *message)
{
    uint32_t startMs;
    if (!ReadClockMs(&startMs))
    {
        return RECEIVE_ERROR;
    }
    ReceiveResult result = ReadMessage(port, startMs, timeoutMs, seq, message);
    return result == RECEIVE_OK && message->type != type ? RECEIVE_ERROR : result;
}

static bool RunMockStm32(TestPort *port)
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

static bool RunJetson(TestPort *port)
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

static bool RunModeMock(TestPort *port, const ModeScenario *scenario)
{
    ProtocolMessage cached = {.type = MESSAGE_COMMAND_RESPONSE};
    bool hasResponse = false;
    /* 비상정지는 실행 중에, 시작 명령은 대기 중에 시험한다. */
    bool isRunning = scenario->request == MODE_REQUEST_ESTOP && !scenario->wrapSequence;
    bool isEStopActive = false;
    unsigned executions = 0;
    unsigned stopExecutions = 0;
    uint8_t cachedRequest = 0;
    for (unsigned received = scenario->wrapSequence ? 0U : 1U; received <= scenario->expectedTransmissions; ++received)
    {
        ProtocolMessage command;
        uint8_t seq;
        if (scenario->wrapSequence && received == 1)
        {
            for (unsigned i = 1; i <= UINT8_MAX; ++i)
            {
                if (ReceiveMessage(port, MESSAGE_HEARTBEAT, IO_TIMEOUT_MS, &seq, &command) != RECEIVE_OK ||
                    seq != (uint8_t)(COMMAND_SEQ + i))
                {
                    return false;
                }
            }
        }
        uint8_t request = received == 0 ? MODE_REQUEST_START : scenario->request;
        if (ReceiveMessage(port, MESSAGE_MODE_COMMAND, IO_TIMEOUT_MS, &seq, &command) != RECEIVE_OK ||
            seq != COMMAND_SEQ || command.fields.modeCommand.request != request)
        {
            return false;
        }
        CommandResponse *response = &cached.fields.commandResponse;
        /* 실행 중의 유효한 비상정지는 이전 시작 명령의 응답으로 대체할 수 없다. */
        bool mustStop = request == MODE_REQUEST_ESTOP && (!isEStopActive || cachedRequest != request);
        if (!hasResponse || response->commandSeq != seq || mustStop)
        {
            ++executions;
            cachedRequest = request;
            if (request == MODE_REQUEST_ESTOP)
            {
                ++stopExecutions;
            }
            response->commandSeq = seq;
            response->commandType = (uint8_t)command.type;
            isEStopActive = command.fields.modeCommand.request == MODE_REQUEST_ESTOP;
            response->result = (!isEStopActive && isRunning) ? 6U : 0U;
            isRunning = !isEStopActive;
            hasResponse = true;
        }
        printf("STM32 RX 0x11 request=%u SEQ=%u received=%u executions=%u\n",
               (unsigned)request, (unsigned)seq, received, executions);
        if (received != 0 && received <= scenario->droppedResponses)
        {
            puts("STM32 dropped 0x9F");
            continue;
        }
        if (scenario->mixReports)
        {
            ProtocolMessage status = {.type = MESSAGE_SYSTEM_STATUS, .fields.systemStatus.mode = 1};
            ProtocolMessage stale = cached;
            stale.fields.commandResponse.commandSeq = (uint8_t)(seq - 1U);
            if (!SendMessage(port, &status, STATUS_SEQ - 1U) || !SendMessage(port, &stale, STATUS_SEQ))
            {
                return false;
            }
        }
        if (!SendMessage(port, &cached, STATUS_SEQ + 1U))
        {
            return false;
        }
    }
    if (scenario->expectTimeout || isEStopActive)
    {
        /* 마지막 응답 대기 이후까지 PTY를 열어 두고 초과 송신도 검사한다. */
        struct pollfd descriptor = {.fd = port->fd, .events = POLLIN};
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
    return executions == (scenario->wrapSequence ? 2U : 1U) &&
           (scenario->request == MODE_REQUEST_ESTOP ? stopExecutions == 1 && isEStopActive && !isRunning : isRunning);
}

static ReceiveResult WaitForModeResponse(TestPort *port, ProtocolMessage *reply, uint8_t *seq)
{
    uint32_t startMs;
    if (!ReadClockMs(&startMs))
    {
        return RECEIVE_ERROR;
    }
    for (;;)
    {
        ReceiveResult result = ReadMessage(port, startMs, RESPONSE_TIMEOUT_MS, seq, reply);
        if (result != RECEIVE_OK)
        {
            return result;
        }
        if (reply->type == MESSAGE_SYSTEM_STATUS)
        {
            port->lastStatus = reply->fields.systemStatus;
            ++port->statusCount;
        }
        if (reply->type == MESSAGE_COMMAND_RESPONSE && reply->fields.commandResponse.commandType == MESSAGE_MODE_COMMAND &&
            reply->fields.commandResponse.commandSeq == COMMAND_SEQ)
        {
            return RECEIVE_OK;
        }
    }
}

static ModeResult SendModeCommand(TestPort *port, uint8_t request, unsigned *transmissions)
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
        ReceiveResult result = WaitForModeResponse(port, &reply, &seq);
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

static bool RunModeJetson(TestPort *port, const ModeScenario *scenario)
{
    unsigned transmissions = 0;
    if (scenario->wrapSequence)
    {
        if (SendModeCommand(port, MODE_REQUEST_START, &transmissions) != MODE_ACKNOWLEDGED || transmissions != 1)
        {
            return false;
        }
        const ProtocolMessage heartbeat = {.type = MESSAGE_HEARTBEAT};
        for (unsigned i = 1; i <= UINT8_MAX; ++i)
        {
            if (!SendMessage(port, &heartbeat, (uint8_t)(COMMAND_SEQ + i)))
            {
                return false;
            }
        }
        transmissions = 0;
    }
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
    return result == MODE_ACKNOWLEDGED && transmissions == scenario->expectedTransmissions &&
           (!scenario->mixReports || (port->statusCount == 1 && port->lastStatus.mode == 1));
}

/* 두 프레임을 한 번에 기록하고 첫 번째 메시지를 반환한 뒤에도 뒤의 바이트가 남는지 확인한다. */
static bool CheckConsecutiveReads(int master, int slave)
{
    const ProtocolMessage status = {.type = MESSAGE_SYSTEM_STATUS, .fields.systemStatus.mode = 3};
    const ProtocolMessage ack = {.type = MESSAGE_COMMAND_RESPONSE, .fields.commandResponse = {7, MESSAGE_MODE_COMMAND, 0}};
    uint8_t bytes[2 * MAX_PROTOCOL_FRAME_BYTES];
    size_t first = 0;
    size_t second = 0;
    if (!EncodeProtocolFrame(&status, 41, bytes, sizeof(bytes), &first) ||
        !EncodeProtocolFrame(&ack, 42, bytes + first, sizeof(bytes) - first, &second) ||
        write(slave, bytes, first + second) != (ssize_t)(first + second))
    {
        return false;
    }
    TestPort port = {.fd = master};
    uint8_t seq;
    ProtocolMessage message;
    return ReceiveMessage(&port, MESSAGE_SYSTEM_STATUS, IO_TIMEOUT_MS, &seq, &message) == RECEIVE_OK &&
           seq == 41 && message.fields.systemStatus.mode == 3 &&
           ReceiveMessage(&port, MESSAGE_COMMAND_RESPONSE, IO_TIMEOUT_MS, &seq, &message) == RECEIVE_OK &&
           seq == 42 && message.fields.commandResponse.commandSeq == 7;
}

int main(int argc, char **argv)
{
    ModeScenario scenario = {.request = MODE_REQUEST_START, .droppedResponses = 1, .expectedTransmissions = 2};
    bool consecutive = argc == 2 && strcmp(argv[1], "consecutive") == 0;
    bool testMode = argc == 2 && !consecutive;
    if (testMode && strcmp(argv[1], "estop-retry") == 0)
    {
        scenario = (ModeScenario){.request = MODE_REQUEST_ESTOP, .droppedResponses = 4, .expectedTransmissions = 5};
    }
    else if (testMode && strcmp(argv[1], "estop-wrap") == 0)
    {
        scenario = (ModeScenario){.request = MODE_REQUEST_ESTOP, .droppedResponses = 1, .expectedTransmissions = 2, .wrapSequence = true};
    }
    else if (testMode && strcmp(argv[1], "status-before-ack") == 0)
    {
        scenario = (ModeScenario){.request = MODE_REQUEST_ESTOP, .expectedTransmissions = 1, .mixReports = true};
    }
    else if (testMode && strcmp(argv[1], "mode-timeout") == 0)
    {
        scenario = (ModeScenario){.request = MODE_REQUEST_START, .droppedResponses = 4, .expectedTransmissions = 4, .expectTimeout = true};
    }
    else if (argc != 1 && !consecutive && !(testMode && strcmp(argv[1], "mode-retry") == 0))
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
    if (consecutive)
    {
        bool success = CheckConsecutiveReads(master, slave);
        close(master);
        close(slave);
        return success ? EXIT_SUCCESS : EXIT_FAILURE;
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
        TestPort port = {.fd = slave};
        bool success = testMode ? RunModeMock(&port, &scenario) : RunMockStm32(&port);
        if (!success)
        {
            fputs("Mock STM32 exchange failed\n", stderr);
        }
        close(slave);
        fflush(stdout);
        _exit(success ? EXIT_SUCCESS : EXIT_FAILURE);
    }

    close(slave);
    TestPort port = {.fd = master};
    bool success = testMode ? RunModeJetson(&port, &scenario) : RunJetson(&port);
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
