#include "protocol/protocol_frame.h"
#include "protocol/little_endian.h"
#include "protocol/message_payload.h"

#include <string.h>

#define SOF_FIRST 0xA5U
#define SOF_SECOND 0x5AU
#define FRAME_TIMEOUT_MS 20U
#define PAYLOAD_OFFSET 5U

static uint16_t CalculateCrc(const uint8_t *bytes, size_t length)
{
    uint16_t crc = 0xffffU;
    for (size_t i = 0; i < length; ++i)
    {
        crc ^= (uint16_t)((uint16_t)bytes[i] << 8);
        for (unsigned bit = 0; bit < 8U; ++bit)
        {
            uint16_t polynomial = (crc & 0x8000U) ? 0x1021U : 0U;
            crc = (uint16_t)((crc << 1) ^ polynomial);
        }
    }
    return crc;
}

bool EncodeProtocolFrame(const ProtocolMessage *message, uint8_t seq, uint8_t *output, size_t capacity, size_t *written)
{
    uint8_t bytes[MAX_PROTOCOL_FRAME_BYTES] = {SOF_FIRST, SOF_SECOND};
    size_t payloadLen = 0;
    if (message == NULL || output == NULL || written == NULL ||
        !EncodeMessagePayload(message, bytes + PAYLOAD_OFFSET, MAX_PROTOCOL_PAYLOAD_BYTES, &payloadLen) ||
        capacity < PROTOCOL_FRAME_OVERHEAD_BYTES + payloadLen)
    {
        return false;
    }
    bytes[2] = (uint8_t)payloadLen;
    bytes[3] = (uint8_t)message->type;
    bytes[4] = seq;
    WriteUint16LE(bytes + PAYLOAD_OFFSET + payloadLen, CalculateCrc(bytes + 2, 3U + payloadLen));
    *written = PROTOCOL_FRAME_OVERHEAD_BYTES + payloadLen;
    memcpy(output, bytes, *written);
    return true;
}

static void ConsumeBytes(FrameReceiver *receiver, size_t count)
{
    receiver->used = (uint8_t)(receiver->used - count);
    memmove(receiver->bytes, receiver->bytes + count, receiver->used);
}

static void ProcessBufferedFrames(FrameReceiver *receiver, FrameHandler handler, void *context)
{
    const uint8_t *bytes = receiver->bytes;
    while (receiver->used != 0U)
    {
        if (bytes[0] != SOF_FIRST || (receiver->used >= 2U && bytes[1] != SOF_SECOND))
        {
            ConsumeBytes(receiver, 1);
            continue;
        }
        if (receiver->used < 3U)
        {
            return;
        }
        size_t payloadLen = bytes[2];
        if (payloadLen > MAX_PROTOCOL_PAYLOAD_BYTES)
        {
            ++receiver->lengthErrors;
        }
        else if (receiver->used >= 4U && (bytes[3] == 0 || bytes[3] == 0xffU))
        {
            ++receiver->typeErrors;
        }
        else
        {
            size_t frameLen = PROTOCOL_FRAME_OVERHEAD_BYTES + payloadLen;
            if (receiver->used < frameLen)
            {
                return;
            }
            if (CalculateCrc(bytes + 2, 3U + payloadLen) == ReadUint16LE(bytes + PAYLOAD_OFFSET + payloadLen))
            {
                ReceivedFrame frame = {.type = bytes[3], .seq = bytes[4], .payloadLen = bytes[2]};
                memcpy(frame.payload, bytes + PAYLOAD_OFFSET, payloadLen);
                ConsumeBytes(receiver, frameLen);
                handler(&frame, context);
                continue;
            }
            ++receiver->crcErrors;
        }
        /* 잘못된 LEN이 다음 SOF까지 삼켰을 수 있으므로 후보의 두 번째 바이트부터 다시 찾는다. */
        ConsumeBytes(receiver, 1);
    }
}

bool ReceiveFrameBytes(FrameReceiver *receiver, const uint8_t *input, size_t length, uint32_t nowMs,
                       FrameHandler handler, void *context)
{
    if (receiver == NULL || handler == NULL || (input == NULL && length != 0U))
    {
        return false;
    }
    if (receiver->used != 0U && (uint32_t)(nowMs - receiver->lastByteMs) >= FRAME_TIMEOUT_MS)
    {
        ++receiver->timeouts;
        /* 끊긴 후보 안에 이미 완전히 도착한 다음 프레임이 있으면 먼저 전달한다. */
        while (receiver->used != 0U)
        {
            ConsumeBytes(receiver, 1);
            ProcessBufferedFrames(receiver, handler, context);
        }
    }
    for (size_t i = 0; i < length; ++i)
    {
        receiver->bytes[receiver->used++] = input[i];
        ProcessBufferedFrames(receiver, handler, context);
    }
    if (length != 0U)
    {
        receiver->lastByteMs = nowMs;
    }
    return true;
}
