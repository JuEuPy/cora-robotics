#ifndef CORA_LITTLE_ENDIAN_H
#define CORA_LITTLE_ENDIAN_H

#include <stdint.h>

uint16_t ReadUint16LE(const uint8_t *bytes);
int16_t ReadInt16LE(const uint8_t *bytes);
void WriteUint16LE(uint8_t *bytes, uint16_t value);
void WriteInt16LE(uint8_t *bytes, int16_t value);
uint32_t ReadUint32LE(const uint8_t *bytes);
int32_t ReadInt32LE(const uint8_t *bytes);
void WriteUint32LE(uint8_t *bytes, uint32_t value);
void WriteInt32LE(uint8_t *bytes, int32_t value);

#endif
