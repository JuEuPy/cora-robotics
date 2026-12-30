#include "protocol/drive_command.h"
#include "protocol/message_payload.h"

#include <stdio.h>
#include <string.h>

static bool CheckVector(DriveCommand expected, const uint8_t bytes[4])
{
    uint8_t encoded[5] = {0, 0, 0, 0, 0xa5};
    DriveCommand decoded = {0};
    return EncodeDriveCommand(&expected, encoded, sizeof(encoded)) &&
           memcmp(encoded, bytes, 4) == 0 && encoded[4] == 0xa5 &&
           DecodeDriveCommand(bytes, 4, &decoded) &&
           decoded.speedMmps == expected.speedMmps && decoded.angularVelMradps == expected.angularVelMradps;
}

int main(void)
{
    const uint8_t padded[MAX_PROTOCOL_PAYLOAD_BYTES + 1U] = {0xc8, 0, 0x9c, 0xff};
    const size_t lengths[] = {4, 32, 33};
    for (size_t i = 0; i < sizeof(lengths) / sizeof(lengths[0]); ++i)
    {
        DriveCommand direct = {0};
        ProtocolMessage generic = {0};
        bool valid = lengths[i] <= MAX_PROTOCOL_PAYLOAD_BYTES;
        if (DecodeDriveCommand(padded, lengths[i], &direct) != valid ||
            DecodeMessagePayload(MESSAGE_DRIVE_COMMAND, padded, lengths[i], &generic) != valid)
        {
            puts("Drive decoder length disagreement");
            return 1;
        }
    }
    const uint8_t extended[] = {0xc8, 0x00, 0x9c, 0xff, 0xa5};
    if (!CheckVector((DriveCommand){200, -100}, extended) ||
        !CheckVector((DriveCommand){INT16_MIN, INT16_MAX}, (uint8_t[]){0, 0x80, 0xff, 0x7f}) ||
        !CheckVector((DriveCommand){INT16_MAX, INT16_MIN}, (uint8_t[]){0xff, 0x7f, 0, 0x80}) ||
        !CheckVector((DriveCommand){-1, 0}, (uint8_t[]){0xff, 0xff, 0, 0}))
    {
        puts("Drive command byte vector failed");
        return 1;
    }

    DriveCommand command = {0};
    uint8_t output[] = {1, 2, 3, 4};
    if (!DecodeDriveCommand(extended, sizeof(extended), &command) ||
        command.speedMmps != 200 || command.angularVelMradps != -100)
    {
        puts("Extended payload failed");
        return 1;
    }
    for (size_t length = 0; length < DRIVE_COMMAND_PAYLOAD_BYTES; ++length)
    {
        if (EncodeDriveCommand(&command, output, length) || DecodeDriveCommand(output, length, &command) ||
            memcmp(output, (uint8_t[]){1, 2, 3, 4}, sizeof(output)) != 0 ||
            command.speedMmps != 200 || command.angularVelMradps != -100)
        {
            puts("Short buffer handling failed");
            return 1;
        }
    }
    if (EncodeDriveCommand(NULL, output, sizeof(output)) || EncodeDriveCommand(&command, NULL, 4) ||
        DecodeDriveCommand(NULL, 4, &command) || DecodeDriveCommand(extended, 4, NULL))
    {
        puts("NULL argument accepted");
        return 1;
    }
    return 0;
}
