#ifndef CORA_PAYLOAD_VALIDATION_H
#define CORA_PAYLOAD_VALIDATION_H

#include <stddef.h>
#include <stdint.h>

#define MAX_PROTOCOL_PAYLOAD_BYTES 32U

typedef enum
{
    PAYLOAD_VALID,
    PAYLOAD_UNKNOWN_TYPE,
    PAYLOAD_INVALID_LENGTH,
    PAYLOAD_INVALID_VALUE,
    PAYLOAD_MISSING_BUFFER
} PayloadValidation;

/* Validate after frame checks. A zero-length payload may use a NULL pointer. */
PayloadValidation ValidatePayload(uint8_t type, const uint8_t *payload, size_t length);

#endif
