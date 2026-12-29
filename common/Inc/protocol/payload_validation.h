#ifndef CORA_PAYLOAD_VALIDATION_H
#define CORA_PAYLOAD_VALIDATION_H

#include <stddef.h>
#include <stdint.h>
#include "protocol/protocol_types.h"

/* Validate after frame checks. A zero-length payload may use a NULL pointer. */
PayloadValidation ValidatePayload(uint8_t type, const uint8_t *payload, size_t length);

#endif
