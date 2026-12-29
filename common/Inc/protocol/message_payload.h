#ifndef CORA_MESSAGE_PAYLOAD_H
#define CORA_MESSAGE_PAYLOAD_H

#include "protocol/drive_command.h"
#include "protocol/payload_validation.h"

#include "protocol/protocol_types.h"

/* On failure outputs remain unchanged. NULL payload is valid for zero bytes. */
bool EncodeMessagePayload(const ProtocolMessage *message, uint8_t *payload, size_t capacity, size_t *written);
bool DecodeMessagePayload(uint8_t type, const uint8_t *payload, size_t length, ProtocolMessage *message);

#endif
