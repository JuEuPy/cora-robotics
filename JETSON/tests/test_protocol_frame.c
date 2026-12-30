#include "protocol/protocol_frame.h"
#include "protocol/message_payload.h"

#include <stdio.h>
#include <string.h>

static const uint8_t DRIVE[] = {0xa5, 0x5a, 4, 0x21, 7, 0xc8, 0, 0x9c, 0xff, 0x65, 0x52};
static const uint8_t HEARTBEAT[] = {0xa5, 0x5a, 0, 0x12, 0xff, 0x7d, 0xb7};

typedef struct CaptureTag
{
    size_t count;
    ReceivedFrame last;
} Capture;

static void CaptureFrame(const ReceivedFrame *frame, void *context)
{
    Capture *capture = context;
    ++capture->count;
    capture->last = *frame;
}

static bool CheckDrive(const Capture *capture)
{
    ProtocolMessage message;
    return capture->count == 1 && capture->last.type == MESSAGE_DRIVE_COMMAND && capture->last.seq == 7 &&
           capture->last.payloadLen == 4 &&
           DecodeMessagePayload(capture->last.type, capture->last.payload, capture->last.payloadLen, &message) &&
           message.fields.driveCommand.speedMmps == 200 && message.fields.driveCommand.angularVelMradps == -100;
}

static bool CheckEncoding(void)
{
    ProtocolMessage message = {.type = MESSAGE_DRIVE_COMMAND, .fields.driveCommand = {200, -100}};
    uint8_t bytes[MAX_PROTOCOL_FRAME_BYTES] = {0};
    size_t written = 99;
    if (EncodeProtocolFrame(&message, 7, bytes, sizeof(DRIVE) - 1, &written) ||
        EncodeProtocolFrame(NULL, 7, bytes, sizeof(bytes), &written) ||
        EncodeProtocolFrame(&message, 7, NULL, sizeof(bytes), &written) ||
        EncodeProtocolFrame(&message, 7, bytes, sizeof(bytes), NULL) || written != 99 || bytes[0] != 0)
    {
        return false;
    }
    if (!EncodeProtocolFrame(&message, 7, bytes, sizeof(DRIVE), &written) ||
        written != sizeof(DRIVE) || memcmp(bytes, DRIVE, sizeof(DRIVE)) != 0)
    {
        return false;
    }
    message.type = MESSAGE_HEARTBEAT;
    if (!EncodeProtocolFrame(&message, 255, bytes, sizeof(bytes), &written) ||
        written != sizeof(HEARTBEAT) || memcmp(bytes, HEARTBEAT, written) != 0)
    {
        return false;
    }
    message.type = MESSAGE_REPORT_REQUEST;
    message.fields.reportRequest.count = MAX_PROTOCOL_PAYLOAD_BYTES;
    memset(message.fields.reportRequest.types, MESSAGE_SYSTEM_STATUS, MAX_PROTOCOL_PAYLOAD_BYTES);
    FrameReceiver receiver = {0};
    Capture capture = {0};
    return EncodeProtocolFrame(&message, 0, bytes, sizeof(bytes), &written) &&
           written == MAX_PROTOCOL_FRAME_BYTES &&
           ReceiveFrameBytes(&receiver, bytes, written, 0, CaptureFrame, &capture) && capture.count == 1 &&
           capture.last.payloadLen == MAX_PROTOCOL_PAYLOAD_BYTES &&
           memcmp(capture.last.payload, message.fields.reportRequest.types, MAX_PROTOCOL_PAYLOAD_BYTES) == 0;
}

static bool CheckStream(void)
{
    for (size_t split = 0; split <= sizeof(DRIVE); ++split)
    {
        FrameReceiver receiver = {0};
        Capture capture = {0};
        ReceiveFrameBytes(&receiver, DRIVE, split, UINT32_MAX - 10U, CaptureFrame, &capture);
        ReceiveFrameBytes(&receiver, DRIVE + split, sizeof(DRIVE) - split, 8, CaptureFrame, &capture);
        if (receiver.timeouts != 0 || !CheckDrive(&capture))
        {
            return false;
        }
    }
    /* 첫 프레임 PAYLOAD가 SOF와 같아도 다음 프레임 경계가 유지되어야 한다. */
    const uint8_t stream[] = {0, 0xa5, 0xa5, 0x5a, 2, 0x13, 1, 0xa5, 0x5a, 0xf0, 0xfb,
                              0xa5, 0x5a, 0, 0x12, 0xff, 0x7d, 0xb7};
    FrameReceiver receiver = {0};
    Capture capture = {0};
    ReceiveFrameBytes(&receiver, stream, sizeof(stream), 0, CaptureFrame, &capture);
    return capture.count == 2 && capture.last.type == MESSAGE_HEARTBEAT && capture.last.payloadLen == 0 &&
           capture.last.seq == 255 && receiver.crcErrors == 0 && receiver.used == 0;
}

static bool CheckRecovery(void)
{
    FrameReceiver receiver = {0};
    Capture capture = {0};
    const uint8_t rejected[] = {0xa5, 0x5a, 33, 0xa5, 0x5a, 0, 0, 0xa5, 0x5a, 0, 0xff};
    ReceiveFrameBytes(&receiver, rejected, sizeof(rejected), 0, CaptureFrame, &capture);
    uint8_t damaged[sizeof(DRIVE)];
    memcpy(damaged, DRIVE, sizeof(DRIVE));
    damaged[5] ^= 1;
    ReceiveFrameBytes(&receiver, damaged, sizeof(damaged), 1, CaptureFrame, &capture);
    /* 손상된 LEN 때문에 다음 SOF가 앞 후보의 CRC 위치에 들어간 경우. */
    const uint8_t prefix[] = {0xa5, 0x5a, 0, 0x12, 7};
    ReceiveFrameBytes(&receiver, prefix, sizeof(prefix), 1, CaptureFrame, &capture);
    ReceiveFrameBytes(&receiver, DRIVE, sizeof(DRIVE), 1, CaptureFrame, &capture);
    if (!CheckDrive(&capture) || receiver.crcErrors != 2 || receiver.lengthErrors != 1 || receiver.typeErrors != 2)
    {
        return false;
    }
    capture.count = 0;
    ReceiveFrameBytes(&receiver, DRIVE, 5, 2, CaptureFrame, &capture);
    ReceiveFrameBytes(&receiver, DRIVE + 5, sizeof(DRIVE) - 5, 22, CaptureFrame, &capture);
    ReceiveFrameBytes(&receiver, DRIVE, sizeof(DRIVE), 23, CaptureFrame, &capture);
    return receiver.timeouts == 1 && CheckDrive(&capture);
}

static bool CheckValidationLayers(void)
{
    FrameReceiver receiver = {0};
    Capture capture = {0};
    ProtocolMessage message;
    const uint8_t invalidMode[] = {0xa5, 0x5a, 1, 0x11, 1, 0, 0x16, 0xb5};
    const uint8_t unknown[] = {0xa5, 0x5a, 0, 0x77, 1, 0x73, 0x4d};
    ReceiveFrameBytes(&receiver, invalidMode, sizeof(invalidMode), 0, CaptureFrame, &capture);
    if (capture.count != 1 || DecodeMessagePayload(capture.last.type, capture.last.payload,
                                                   capture.last.payloadLen, &message))
    {
        return false;
    }
    ReceiveFrameBytes(&receiver, unknown, sizeof(unknown), 0, CaptureFrame, &capture);
    return capture.count == 2 && capture.last.type == 0x77 && capture.last.seq == 1 &&
           !ReceiveFrameBytes(&receiver, NULL, 1, 0, CaptureFrame, &capture);
}

static bool CheckTimeoutDiscard(void)
{
    FrameReceiver receiver = {0};
    Capture capture = {0};
    const uint8_t prefix[] = {0xa5, 0x5a, 32, 0x13, 1};
    ReceiveFrameBytes(&receiver, prefix, sizeof(prefix), 100, CaptureFrame, &capture);
    ReceiveFrameBytes(&receiver, HEARTBEAT, sizeof(HEARTBEAT), 101, CaptureFrame, &capture);
    ReceiveFrameBytes(&receiver, NULL, 0, 121, CaptureFrame, &capture);
    if (capture.count != 0 || receiver.used != 0 || receiver.timeouts != 1)
    {
        return false;
    }
    ReceiveFrameBytes(&receiver, DRIVE, sizeof(DRIVE), 122, CaptureFrame, &capture);
    return CheckDrive(&capture);
}

int main(void)
{
    if (!CheckEncoding() || !CheckStream() || !CheckRecovery() || !CheckValidationLayers() || !CheckTimeoutDiscard())
    {
        puts("Protocol frame test failed");
        return 1;
    }
    return 0;
}
