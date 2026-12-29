#include "drive_command.h"

static void WriteInt16LE(uint8_t *bytes, int16_t value)
{
    uint16_t bits = (uint16_t)value;
    bytes[0] = (uint8_t)(bits & 0xffU);
    bytes[1] = (uint8_t)(bits >> 8);
}

static int16_t ReadInt16LE(const uint8_t *bytes)
{
    int32_t value = bytes[0] | ((int32_t)bytes[1] << 8);
    if (value > INT16_MAX)
    {
        value -= 65536;
    }
    return (int16_t)value;
}

bool EncodeDriveCommand(const DriveCommand *command, uint8_t *payload, size_t capacity)
{
    if (command == NULL || payload == NULL || capacity < DRIVE_COMMAND_PAYLOAD_BYTES)
    {
        return false;
    }
    WriteInt16LE(payload, command->speedMmps);
    WriteInt16LE(payload + 2, command->angularVelMradps);
    return true;
}

bool DecodeDriveCommand(const uint8_t *payload, size_t payloadLen, DriveCommand *command)
{
    if (payload == NULL || command == NULL || payloadLen < DRIVE_COMMAND_PAYLOAD_BYTES)
    {
        return false;
    }
    command->speedMmps = ReadInt16LE(payload);
    command->angularVelMradps = ReadInt16LE(payload + 2);
    return true;
}
