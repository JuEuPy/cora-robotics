#include "protocol/little_endian.h"

uint16_t ReadUint16LE(const uint8_t *bytes)
{
    return (uint16_t)(bytes[0] | ((uint16_t)bytes[1] << 8));
}

int16_t ReadInt16LE(const uint8_t *bytes)
{
    uint16_t bits = ReadUint16LE(bytes);
    if (bits > INT16_MAX)
    {
        return (int16_t)(-1 - (int16_t)(UINT16_MAX - bits));
    }
    return (int16_t)bits;
}

void WriteUint16LE(uint8_t *bytes, uint16_t value)
{
    bytes[0] = (uint8_t)value;
    bytes[1] = (uint8_t)(value >> 8);
}

void WriteInt16LE(uint8_t *bytes, int16_t value)
{
    WriteUint16LE(bytes, (uint16_t)value);
}

uint32_t ReadUint32LE(const uint8_t *bytes)
{
    return ReadUint16LE(bytes) | ((uint32_t)ReadUint16LE(bytes + 2) << 16);
}

int32_t ReadInt32LE(const uint8_t *bytes)
{
    uint32_t bits = ReadUint32LE(bytes);
    if (bits > INT32_MAX)
    {
        return (int32_t)(-1 - (int32_t)(UINT32_MAX - bits));
    }
    return (int32_t)bits;
}

void WriteUint32LE(uint8_t *bytes, uint32_t value)
{
    WriteUint16LE(bytes, (uint16_t)value);
    WriteUint16LE(bytes + 2, (uint16_t)(value >> 16));
}

void WriteInt32LE(uint8_t *bytes, int32_t value)
{
    WriteUint32LE(bytes, (uint32_t)value);
}
