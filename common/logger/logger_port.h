#ifndef CORA_LOGGER_PORT_H
#define CORA_LOGGER_PORT_H

#include "logger_types.h"

#ifdef __cplusplus
extern "C"
{
#endif

/* Prepare platform-specific log storage before logging begins. */
bool InitLogPort(void);

/* Both output pointers must be valid. On clock failure, return false with
 * timeMs = 0 and timeBase = LOG_TIME_UNAVAILABLE.
 */
bool GetLogTime(uint64_t *timeMs, LogTimeBase *timeBase);

/* Consume or copy the record before returning; the record is caller-owned.
 * Return false on storage failure. Success does not imply power-loss durability.
 */
bool WriteLog(const LogRecord *record);

#ifdef __cplusplus
}
#endif

#endif
