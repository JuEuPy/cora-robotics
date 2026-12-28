#ifndef CORA_LOGGER_PORT_H
#define CORA_LOGGER_PORT_H

#include "logger_types.h"

#ifdef __cplusplus
extern "C"
{
#endif

/* Prepare platform-specific log storage before logging begins. */
bool InitLogPort(void);

/* Stop accepting records, drain pending writes and release platform resources.
 * Return false if any accepted record failed to save or a record was rejected.
 */
bool DeinitLogPort(void);

/* Both output pointers must be valid. On clock failure, return false with
 * timeMs = 0 and timeBase = LOG_TIME_UNAVAILABLE.
 */
bool GetLogTime(uint64_t *timeMs, LogTimeBase *timeBase);

/* Consume or copy the record and its referenced strings before returning.
 * Return true if accepted; storage may be asynchronous.
 * Success does not imply power-loss durability.
 */
bool WriteLog(const LogRecord *record);

#ifdef __cplusplus
}
#endif

#endif
