#ifndef CORA_DRIVE_COMMAND_H
#define CORA_DRIVE_COMMAND_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define DRIVE_COMMAND_PAYLOAD_BYTES 4U

typedef struct DriveCommandTag
{
    int16_t speedMmps;
    int16_t angularVelMradps;
} DriveCommand;

/* 0x21 payload only. Encode writes four bytes. Decode skips trailing fields. */
bool EncodeDriveCommand(const DriveCommand *command, uint8_t *payload, size_t capacity);
bool DecodeDriveCommand(const uint8_t *payload, size_t payloadLen, DriveCommand *command);

#endif
