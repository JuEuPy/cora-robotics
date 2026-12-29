#include "protocol/payload_validation.h"
#include "protocol/little_endian.h"

#include <stdbool.h>

typedef struct PayloadLayoutTag
{
    uint8_t type;
    uint8_t prefixBytes;
    uint8_t itemBytes;
    uint8_t countOffset;
} PayloadLayout;

/* itemBytes is zero for fixed prefixes. Counts describe the wire data,
 * independent of the number of actuators fitted to a particular vehicle. */
static const PayloadLayout PAYLOAD_LAYOUTS[] = {
    {0x11, 1, 0, 0}, {0x12, 0, 0, 0}, {0x13, 0, 0, 0}, {0x21, 4, 0, 0},
    {0x31, 3, 2, 2}, {0x32, 3, 1, 2}, {0x41, 3, 1, 2}, {0x91, 13, 0, 0},
    {0x93, 6, 0, 0}, {0x9F, 3, 0, 0}, {0xA1, 14, 0, 0}, {0xB1, 3, 2, 1},
    {0xB2, 3, 1, 1}, {0xC1, 3, 1, 1}, {0xC2, 1, 1, 0}, {0xD1, 1, 2, 0}
};

static bool ArePercentagesValid(const uint8_t *values, size_t count, bool allowUnknown)
{
    for (size_t i = 0; i < count; ++i)
    {
        if (values[i] > 100U && !(allowUnknown && values[i] == UINT8_MAX))
        {
            return false;
        }
    }
    return true;
}

static bool AreFieldsValid(uint8_t type, const uint8_t *payload)
{
    switch (type)
    {
        case 0x11:
        case 0x91:
            return payload[0] >= 1U && payload[0] <= 4U;
        case 0x9F:
            return payload[2] <= 7U;
        case 0xA1:
        {
            int16_t headingMrad = ReadInt16LE(payload + 12);
            return headingMrad >= -3142 && headingMrad <= 3142;
        }
        case 0xB1:
            return payload[2] <= 3U;
        case 0xB2:
        case 0xC1:
            return payload[2] <= 3U && ArePercentagesValid(payload + 3, payload[1], false);
        case 0xC2:
            return ArePercentagesValid(payload + 1, payload[0], true);
        default:
            /* Command percentages above 100 are clamped at execution (result 1).
             * Unknown entries in a report request are skipped by its handler. */
            return true;
    }
}

PayloadValidation ValidatePayload(uint8_t type, const uint8_t *payload, size_t length)
{
    if (length > MAX_PROTOCOL_PAYLOAD_BYTES)
    {
        return PAYLOAD_INVALID_LENGTH;
    }
    for (size_t i = 0; i < sizeof(PAYLOAD_LAYOUTS) / sizeof(PAYLOAD_LAYOUTS[0]); ++i)
    {
        const PayloadLayout *layout = &PAYLOAD_LAYOUTS[i];
        if (layout->type != type)
        {
            continue;
        }
        if (length < layout->prefixBytes || (type == 0x12 && length != 0U))
        {
            return PAYLOAD_INVALID_LENGTH;
        }
        if (length != 0U && payload == NULL)
        {
            return PAYLOAD_MISSING_BUFFER;
        }
        if (layout->itemBytes != 0U &&
            payload[layout->countOffset] > (length - layout->prefixBytes) / layout->itemBytes)
        {
            return PAYLOAD_INVALID_LENGTH;
        }
        return AreFieldsValid(type, payload) ? PAYLOAD_VALID : PAYLOAD_INVALID_VALUE;
    }
    return PAYLOAD_UNKNOWN_TYPE;
}
