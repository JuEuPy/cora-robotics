#include "protocol/drive_command.h"

#include "protocol/little_endian.h"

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
    if (payload == NULL || command == NULL || payloadLen < DRIVE_COMMAND_PAYLOAD_BYTES ||
        payloadLen > MAX_PROTOCOL_PAYLOAD_BYTES)
    {
        return false;
    }
    command->speedMmps = ReadInt16LE(payload);
    command->angularVelMradps = ReadInt16LE(payload + 2);
    return true;
}
