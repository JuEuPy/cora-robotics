#include "logger/logger.h"
#include "logger/logger_port.h"

#include <stddef.h>
#include <string.h>

#define LOG_DEVICE_ID_MAX_LEN 31U

static char loggerDeviceId[LOG_DEVICE_ID_MAX_LEN + 1U] = {0};

bool InitLogger(const char *deviceId)
{
    if (deviceId == NULL || deviceId[0] == '\0' || loggerDeviceId[0] != '\0')
    {
        return false;
    }

    const size_t deviceIdLen = strlen(deviceId);
    if (deviceIdLen > LOG_DEVICE_ID_MAX_LEN || !InitLogPort())
    {
        return false;
    }

    memcpy(loggerDeviceId, deviceId, deviceIdLen + 1U);
    return true;
}

bool DeinitLogger(void)
{
    if (loggerDeviceId[0] == '\0')
    {
        return false;
    }

    const bool isDrained = DeinitLogPort();
    loggerDeviceId[0] = '\0';
    return isDrained;
}

static bool IsValidLogPacket(const LogPacketInfo *packet)
{
    return packet != NULL && packet->linkId != NULL && packet->linkId[0] != '\0' &&
           (packet->direction == LOG_DIR_TX || packet->direction == LOG_DIR_RX);
}

static LogPacketInfo CopyLogPacket(const LogPacketInfo *packet)
{
    LogPacketInfo packetInfo = {0};
    if (packet != NULL)
    {
        packetInfo.linkId = packet->linkId;
        packetInfo.direction = packet->direction;
        packetInfo.hasPktType = packet->hasPktType;
        packetInfo.hasSeq = packet->hasSeq;
        packetInfo.hasRefSeq = packet->hasRefSeq;

        if (packet->hasPktType)
        {
            packetInfo.pktType = packet->pktType;
        }
        if (packet->hasSeq)
        {
            packetInfo.seq = packet->seq;
        }
        if (packet->hasRefSeq)
        {
            packetInfo.refSeq = packet->refSeq;
            packetInfo.refPktType = packet->refPktType;
        }
    }
    return packetInfo;
}

static void RecordLog(LogRecord *record)
{
    if (record == NULL || loggerDeviceId[0] == '\0' || record->module == NULL || record->module[0] == '\0' || record->function == NULL ||
        record->function[0] == '\0')
    {
        return;
    }

    record->deviceId = loggerDeviceId;
    if (!GetLogTime(&record->timeMs, &record->timeBase))
    {
        record->timeMs = 0;
        record->timeBase = LOG_TIME_UNAVAILABLE;
    }

    /* Logging failure must not change the caller's control flow. */
    (void)WriteLog(record);
}

void LogComm(const char *module, const char *function, uint32_t lineNum, const LogPacketInfo *packet, const char *message)
{
    if (IsValidLogPacket(packet))
    {
        LogRecord record = {.logType = LOG_TYPE_COMM,
            .module = module,
            .function = function,
            .lineNum = lineNum,
            .callPhase = LOG_PHASE_NONE,
            .message = message,
            .packet = CopyLogPacket(packet)};
        RecordLog(&record);
    }
}

void LogCall(const char *module, const char *function, uint32_t lineNum, LogCallPhase callPhase)
{
    if (callPhase == LOG_PHASE_ENTER || callPhase == LOG_PHASE_EXIT)
    {
        LogRecord record = {.logType = LOG_TYPE_CALL, .module = module, .function = function, .lineNum = lineNum, .callPhase = callPhase};
        RecordLog(&record);
    }
}

void LogError(const char *module, const char *function, uint32_t lineNum, const LogPacketInfo *packet, const char *message)
{
    if (packet == NULL || IsValidLogPacket(packet))
    {
        LogRecord record = {.logType = LOG_TYPE_ERROR,
            .module = module,
            .function = function,
            .lineNum = lineNum,
            .callPhase = LOG_PHASE_NONE,
            .message = message,
            .packet = CopyLogPacket(packet)};
        RecordLog(&record);
    }
}
