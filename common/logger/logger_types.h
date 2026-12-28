#ifndef CORA_LOGGER_TYPES_H
#define CORA_LOGGER_TYPES_H

#include <stdbool.h>
#include <stdint.h>

typedef enum
{
    LOG_TYPE_COMM = 0,
    LOG_TYPE_CALL = 1,
    LOG_TYPE_ERROR = 2
} LogType;

typedef enum
{
    LOG_TIME_UNAVAILABLE = 0,
    LOG_TIME_BOOT,
    LOG_TIME_UNIX
} LogTimeBase;

typedef enum
{
    LOG_DIR_NONE = 0,
    LOG_DIR_TX,
    LOG_DIR_RX
} LogDirection;

typedef enum
{
    LOG_PHASE_NONE = 0,
    LOG_PHASE_ENTER,
    LOG_PHASE_EXIT
} LogCallPhase;

typedef struct LogPacketInfoTag
{
    const char *linkId;
    LogDirection direction;

    bool hasPktType;
    uint8_t pktType;

    bool hasSeq;
    uint8_t seq;

    bool hasRefSeq;
    uint8_t refSeq;
    uint8_t refPktType;
} LogPacketInfo;

/* Internal record only. Serialize fields explicitly before output. */
typedef struct LogRecordTag
{
    LogType logType;

    const char *deviceId;
    uint64_t timeMs;
    LogTimeBase timeBase;

    const char *module;
    const char *function;
    uint32_t lineNum;

    LogCallPhase callPhase;
    const char *message;

    LogPacketInfo packet;
} LogRecord;

#endif
