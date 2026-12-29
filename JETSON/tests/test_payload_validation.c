#include "protocol/payload_validation.h"

#include <stdio.h>

typedef struct TestCaseTag
{
    uint8_t type;
    uint8_t length;
    uint8_t bytes[MAX_PROTOCOL_PAYLOAD_BYTES];
    PayloadValidation expected;
} TestCase;

int main(void)
{
    const TestCase cases[] = {
        {0x11, 1, {4}, PAYLOAD_VALID},
        {0x12, 0, {0}, PAYLOAD_VALID},
        {0x13, 3, {0x93, 0xff, 0xc2}, PAYLOAD_VALID},
        {0x21, 4, {0xc8, 0, 0x9c, 0xff}, PAYLOAD_VALID},
        {0x31, 13, {60, 0, 5}, PAYLOAD_VALID},
        {0x32, 4, {50, 0, 1, 101}, PAYLOAD_VALID},
        {0x41, 4, {50, 0, 1, 100}, PAYLOAD_VALID},
        {0x91, 13, {4}, PAYLOAD_VALID},
        {0x93, 6, {1, 0, 1, 2, 0, 1}, PAYLOAD_VALID},
        {0x9f, 3, {8, 0x31, 0}, PAYLOAD_VALID},
        {0xa1, 14, {[12] = 0xba, 0xf3}, PAYLOAD_VALID},
        {0xb1, 13, {8, 5, 0}, PAYLOAD_VALID},
        {0xb2, 4, {9, 1, 1, 40}, PAYLOAD_VALID},
        {0xc1, 4, {3, 1, 0, 0}, PAYLOAD_VALID},
        {0xc2, 2, {1, 255}, PAYLOAD_VALID},
        {0xd1, 3, {1, 0xfe, 0xff}, PAYLOAD_VALID},
        {0xd1, 32, {1, 0xff, 0xff, 0xaa}, PAYLOAD_VALID},
        {0xb3, 0, {0}, PAYLOAD_UNKNOWN_TYPE},
        {0xe1, 0, {0}, PAYLOAD_UNKNOWN_TYPE},
        {0x11, 1, {0}, PAYLOAD_INVALID_VALUE},
        {0x12, 1, {0}, PAYLOAD_INVALID_LENGTH},
        {0x31, 2, {0}, PAYLOAD_INVALID_LENGTH},
        {0x31, 12, {0, 0, 5}, PAYLOAD_INVALID_LENGTH},
        {0xb2, 32, {0, 255}, PAYLOAD_INVALID_LENGTH},
        {0xc1, 4, {0, 1, 4}, PAYLOAD_INVALID_VALUE},
        {0xc2, 2, {1, 101}, PAYLOAD_INVALID_VALUE},
        {0xb2, 4, {0, 1, 0, 255}, PAYLOAD_INVALID_VALUE},
        {0xa1, 14, {[12] = 0xb9, 0xf3}, PAYLOAD_INVALID_VALUE},
        {0x9f, 3, {0, 0x31, 8}, PAYLOAD_INVALID_VALUE},
        {0x13, 33, {0}, PAYLOAD_INVALID_LENGTH}
    };
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i)
    {
        const TestCase *sample = &cases[i];
        if (ValidatePayload(sample->type, sample->bytes, sample->length) != sample->expected)
        {
            fprintf(stderr, "Failed case %zu (TYPE %02X)\n", i, (unsigned)sample->type);
            return 1;
        }
    }
    return ValidatePayload(0x12, NULL, 0) != PAYLOAD_VALID ||
           ValidatePayload(0x11, NULL, 1) != PAYLOAD_MISSING_BUFFER;
}
