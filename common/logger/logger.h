#ifndef CORA_LOGGER_H
#define CORA_LOGGER_H

#include "logger_types.h"

#ifdef __cplusplus
extern "C"
{
#endif

/* Initialize once before starting tasks or threads. deviceId is copied. */
bool InitLogger(const char *deviceId);

/* Initialize successfully before calling these functions.
 * Strings must have a guaranteed immutable lifetime (UTF-8 for text output).
 * packet may be NULL for a non-communication error.
 * A false hasSeq or hasRefSeq means its corresponding values are absent.
 */
void LogComm(const char *module, const char *function, uint32_t lineNum, const LogPacketInfo *packet, const char *message);

void LogCall(const char *module, const char *function, uint32_t lineNum, LogCallPhase callPhase);

void LogError(const char *module, const char *function, uint32_t lineNum, const LogPacketInfo *packet, const char *message);

/* Define LOG_MODULE once in each calling source file. */
#define LOG_COMM(packet, message) LogComm(LOG_MODULE, __func__, __LINE__, (packet), (message))

#define LOG_CALL(callPhase) LogCall(LOG_MODULE, __func__, __LINE__, (callPhase))

#define LOG_ERROR(packet, message) LogError(LOG_MODULE, __func__, __LINE__, (packet), (message))

#ifdef __cplusplus
}
#endif

#endif
