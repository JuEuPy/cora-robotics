#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif

#include "logger/logger_port.h"

#include <errno.h>
#include <inttypes.h>
#include <limits.h>
#include <pthread.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>

#define MILLISECONDS_PER_SECOND UINT64_C(1000)
#define NANOSECONDS_PER_MILLISECOND 1000000L
#define NANOSECONDS_PER_SECOND 1000000000L

#define LOG_ROOT_DIR "/log"
#define LOG_JETSON_DIR LOG_ROOT_DIR "/jetson"
#define LOG_STM_DIR LOG_ROOT_DIR "/stm"

#define LOG_QUEUE_CAPACITY 256U
#define LOG_ID_SIZE_BYTES 64U
#define LOG_FUNCTION_SIZE_BYTES 128U
#define LOG_MESSAGE_SIZE_BYTES 512U

typedef struct QueuedLogTag
{
    LogRecord record;
    char deviceId[LOG_ID_SIZE_BYTES];
    char module[LOG_ID_SIZE_BYTES];
    char function[LOG_FUNCTION_SIZE_BYTES];
    char message[LOG_MESSAGE_SIZE_BYTES];
    char linkId[LOG_ID_SIZE_BYTES];
} QueuedLog;

static char jetsonLogDir[PATH_MAX] = {0};
static QueuedLog logQueue[LOG_QUEUE_CAPACITY] = {0};
static pthread_mutex_t logQueueMutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t logQueueCond = PTHREAD_COND_INITIALIZER;
static pthread_t logWriterThread;
static size_t queueReadIdx = 0;
static size_t queueWriteIdx = 0;
static size_t queueCount = 0;
static uint64_t droppedLogCnt = 0;
static uint64_t failedLogCnt = 0;
static bool isAcceptingLogs = false;
static bool isWriterReady = false;
static bool isWriterFailed = false;

static void *RunLogWriter(void *arg);

static bool EnsureLogDirectory(const char *home, const char *directory)
{
    char logPath[PATH_MAX] = {0};
    const int pathLen = snprintf(logPath, sizeof(logPath), "%s%s", home, directory);

    if (pathLen < 0 || (size_t)pathLen >= sizeof(logPath))
    {
        return false;
    }

    if (mkdir(logPath, S_IRWXU) == 0)
    {
        return true;
    }

    if (errno != EEXIST)
    {
        return false;
    }

    struct stat directoryInfo = {0};
    return stat(logPath, &directoryInfo) == 0 && S_ISDIR(directoryInfo.st_mode);
}

bool InitLogPort(void)
{
    const char *home = getenv("HOME");

    if (isWriterReady || home == NULL || home[0] != '/')
    {
        return false;
    }

    if (!EnsureLogDirectory(home, LOG_ROOT_DIR) || !EnsureLogDirectory(home, LOG_JETSON_DIR) || !EnsureLogDirectory(home, LOG_STM_DIR))
    {
        return false;
    }

    const int pathLen = snprintf(jetsonLogDir, sizeof(jetsonLogDir), "%s%s", home, LOG_JETSON_DIR);
    if (pathLen < 0 || (size_t)pathLen >= sizeof(jetsonLogDir))
    {
        jetsonLogDir[0] = '\0';
        return false;
    }

    queueReadIdx = 0;
    queueWriteIdx = 0;
    queueCount = 0;
    droppedLogCnt = 0;
    failedLogCnt = 0;
    isWriterFailed = false;
    isAcceptingLogs = true;

    if (pthread_create(&logWriterThread, NULL, RunLogWriter, NULL) != 0)
    {
        isAcceptingLogs = false;
        return false;
    }

    isWriterReady = true;
    return true;
}

bool DeinitLogPort(void)
{
    if (!isWriterReady || pthread_mutex_lock(&logQueueMutex) != 0)
    {
        return false;
    }

    isAcceptingLogs = false;
    const int signalResult = pthread_cond_signal(&logQueueCond);
    const int unlockResult = pthread_mutex_unlock(&logQueueMutex);
    if (signalResult != 0 || unlockResult != 0 || pthread_join(logWriterThread, NULL) != 0)
    {
        return false;
    }

    isWriterReady = false;
    if (droppedLogCnt != 0 || failedLogCnt != 0 || queueCount != 0 || isWriterFailed)
    {
        fprintf(stderr, "Logger shutdown: dropped=%" PRIu64 ", writeFailed=%" PRIu64 ", pending=%zu, workerFailed=%d\n", droppedLogCnt,
            failedLogCnt, queueCount, (int)isWriterFailed);
        return false;
    }
    return true;
}

bool GetLogTime(uint64_t *timeMs, LogTimeBase *timeBase)
{
    if (timeMs == NULL || timeBase == NULL)
    {
        return false;
    }

    *timeMs = 0;
    *timeBase = LOG_TIME_UNAVAILABLE;

    struct timespec currentTime = {0};

    if (clock_gettime(CLOCK_REALTIME, &currentTime) != 0 || currentTime.tv_sec < 0 || currentTime.tv_nsec < 0 ||
        currentTime.tv_nsec >= NANOSECONDS_PER_SECOND)
    {
        return false;
    }

    const uint64_t seconds = (uint64_t)currentTime.tv_sec;
    const uint64_t fractionMs = (uint64_t)(currentTime.tv_nsec / NANOSECONDS_PER_MILLISECOND);

    if (seconds > (UINT64_MAX - fractionMs) / MILLISECONDS_PER_SECOND)
    {
        return false;
    }

    *timeMs = seconds * MILLISECONDS_PER_SECOND + fractionMs;
    *timeBase = LOG_TIME_UNIX;

    return true;
}

static bool WriteJsonString(FILE *logFile, const char *text)
{
    if (text == NULL)
    {
        return fputs("null", logFile) != EOF;
    }

    if (fputc('"', logFile) == EOF)
    {
        return false;
    }

    for (const unsigned char *character = (const unsigned char *)text; *character != '\0'; character++)
    {
        if (*character == '"' || *character == '\\')
        {
            if (fputc('\\', logFile) == EOF || fputc(*character, logFile) == EOF)
            {
                return false;
            }
        }
        else if (*character < 0x20U)
        {
            if (fprintf(logFile, "\\u%04x", (unsigned int)*character) < 0)
            {
                return false;
            }
        }
        else if (fputc(*character, logFile) == EOF)
        {
            return false;
        }
    }

    return fputc('"', logFile) != EOF;
}

static bool WriteOptionalUint8(FILE *logFile, bool hasValue, uint8_t value)
{
    if (!hasValue)
    {
        return fputs("null", logFile) != EOF;
    }

    return fprintf(logFile, "%u", (unsigned int)value) >= 0;
}

static bool WritePacketJson(FILE *logFile, const LogPacketInfo *packet)
{
    if (packet->direction == LOG_DIR_NONE)
    {
        return fputs("null", logFile) != EOF;
    }

    if (fputs("{\"linkId\":", logFile) == EOF || !WriteJsonString(logFile, packet->linkId))
    {
        return false;
    }

    if (fprintf(logFile, ",\"direction\":%d", (int)packet->direction) < 0)
    {
        return false;
    }

    if (fprintf(logFile, ",\"hasPktType\":%s,\"pktType\":", packet->hasPktType ? "true" : "false") < 0 ||
        !WriteOptionalUint8(logFile, packet->hasPktType, packet->pktType))
    {
        return false;
    }

    if (fprintf(logFile, ",\"hasSeq\":%s,\"seq\":", packet->hasSeq ? "true" : "false") < 0 ||
        !WriteOptionalUint8(logFile, packet->hasSeq, packet->seq))
    {
        return false;
    }

    if (fprintf(logFile, ",\"hasRefSeq\":%s,\"refSeq\":", packet->hasRefSeq ? "true" : "false") < 0 ||
        !WriteOptionalUint8(logFile, packet->hasRefSeq, packet->refSeq))
    {
        return false;
    }

    if (fputs(",\"refPktType\":", logFile) == EOF || !WriteOptionalUint8(logFile, packet->hasRefSeq, packet->refPktType))
    {
        return false;
    }

    return fputc('}', logFile) != EOF;
}

static bool WriteRecordJson(FILE *logFile, const LogRecord *record)
{
    if (fprintf(logFile, "{\"logType\":%d,\"deviceId\":", (int)record->logType) < 0 || !WriteJsonString(logFile, record->deviceId))
    {
        return false;
    }

    if (fprintf(logFile, ",\"timeMs\":%" PRIu64 ",\"timeBase\":%d", record->timeMs, (int)record->timeBase) < 0)
    {
        return false;
    }

    if (fputs(",\"module\":", logFile) == EOF || !WriteJsonString(logFile, record->module))
    {
        return false;
    }

    if (fputs(",\"function\":", logFile) == EOF || !WriteJsonString(logFile, record->function))
    {
        return false;
    }

    if (fprintf(logFile, ",\"lineNum\":%" PRIu32 ",\"callPhase\":%d", record->lineNum, (int)record->callPhase) < 0)
    {
        return false;
    }

    if (fputs(",\"message\":", logFile) == EOF || !WriteJsonString(logFile, record->message))
    {
        return false;
    }

    if (fputs(",\"packet\":", logFile) == EOF || !WritePacketJson(logFile, &record->packet))
    {
        return false;
    }

    return fputs("}\n", logFile) != EOF;
}

static bool BuildLogFilePath(char *logPath, size_t pathSize, const LogRecord *record)
{
    char dateText[32] = {0};
    const char *dateName = "undated";

    if (record->timeBase == LOG_TIME_UNIX)
    {
        const uint64_t unixSeconds = record->timeMs / MILLISECONDS_PER_SECOND;
        if (unixSeconds <= (uint64_t)INT64_MAX)
        {
            const time_t seconds = (time_t)unixSeconds;
            struct tm calendar = {0};
            if (seconds >= 0 && (uint64_t)seconds == unixSeconds && localtime_r(&seconds, &calendar) != NULL &&
                strftime(dateText, sizeof(dateText), "%Y-%m-%d", &calendar) != 0)
            {
                dateName = dateText;
            }
        }
    }

    const int pathLen = snprintf(logPath, pathSize, "%s/%s.jsonl", jetsonLogDir, dateName);
    return pathLen >= 0 && (size_t)pathLen < pathSize;
}

static bool SaveLog(const LogRecord *record)
{
    char logPath[PATH_MAX] = {0};
    bool isWritten = false;

    if (BuildLogFilePath(logPath, sizeof(logPath), record))
    {
        FILE *logFile = fopen(logPath, "a");
        if (logFile != NULL)
        {
            isWritten = WriteRecordJson(logFile, record);
            if (fclose(logFile) != 0)
            {
                isWritten = false;
            }
        }
    }

    return isWritten;
}

static bool CopyLogText(char *textBuf, size_t bufSize, const char *text, const char **textOut)
{
    if (text == NULL)
    {
        textBuf[0] = '\0';
        *textOut = NULL;
        return true;
    }

    const size_t textLen = strnlen(text, bufSize);
    if (textLen == bufSize)
    {
        return false;
    }

    memcpy(textBuf, text, textLen + 1U);
    *textOut = textBuf;
    return true;
}

static bool CopyQueuedLog(QueuedLog *queuedLog, const LogRecord *record)
{
    queuedLog->record = *record;
    return CopyLogText(queuedLog->deviceId, sizeof(queuedLog->deviceId), record->deviceId, &queuedLog->record.deviceId) &&
           CopyLogText(queuedLog->module, sizeof(queuedLog->module), record->module, &queuedLog->record.module) &&
           CopyLogText(queuedLog->function, sizeof(queuedLog->function), record->function, &queuedLog->record.function) &&
           CopyLogText(queuedLog->message, sizeof(queuedLog->message), record->message, &queuedLog->record.message) &&
           CopyLogText(queuedLog->linkId, sizeof(queuedLog->linkId), record->packet.linkId, &queuedLog->record.packet.linkId);
}

static void RebindQueuedLog(QueuedLog *queuedLog)
{
    /* After copying a slot, its pointers must reference the new object's buffers. */
    queuedLog->record.deviceId = queuedLog->record.deviceId != NULL ? queuedLog->deviceId : NULL;
    queuedLog->record.module = queuedLog->record.module != NULL ? queuedLog->module : NULL;
    queuedLog->record.function = queuedLog->record.function != NULL ? queuedLog->function : NULL;
    queuedLog->record.message = queuedLog->record.message != NULL ? queuedLog->message : NULL;
    queuedLog->record.packet.linkId = queuedLog->record.packet.linkId != NULL ? queuedLog->linkId : NULL;
}

static bool ReadQueuedLog(QueuedLog *queuedLog)
{
    if (pthread_mutex_lock(&logQueueMutex) != 0)
    {
        isWriterFailed = true;
        return false;
    }

    while (queueCount == 0 && isAcceptingLogs)
    {
        if (pthread_cond_wait(&logQueueCond, &logQueueMutex) != 0)
        {
            isAcceptingLogs = false;
            isWriterFailed = true;
            (void)pthread_mutex_unlock(&logQueueMutex);
            return false;
        }
    }

    if (queueCount == 0)
    {
        (void)pthread_mutex_unlock(&logQueueMutex);
        return false;
    }

    *queuedLog = logQueue[queueReadIdx];
    RebindQueuedLog(queuedLog);
    queueReadIdx = (queueReadIdx + 1U) % LOG_QUEUE_CAPACITY;
    queueCount--;

    if (pthread_mutex_unlock(&logQueueMutex) != 0)
    {
        isWriterFailed = true;
        return false;
    }
    return true;
}

static void *RunLogWriter(void *arg)
{
    (void)arg;
    QueuedLog queuedLog = {0};

    /* File operations run outside the queue mutex. */
    while (ReadQueuedLog(&queuedLog))
    {
        if (!SaveLog(&queuedLog.record))
        {
            failedLogCnt++;
        }
    }
    return NULL;
}

bool WriteLog(const LogRecord *record)
{
    if (record == NULL || pthread_mutex_lock(&logQueueMutex) != 0)
    {
        return false;
    }

    bool isAccepted = false;
    if (isAcceptingLogs && queueCount < LOG_QUEUE_CAPACITY && CopyQueuedLog(&logQueue[queueWriteIdx], record))
    {
        /* Wake the consumer while holding the mutex, then publish the new slot. */
        if (pthread_cond_signal(&logQueueCond) == 0)
        {
            queueWriteIdx = (queueWriteIdx + 1U) % LOG_QUEUE_CAPACITY;
            queueCount++;
            isAccepted = true;
        }
    }

    if (!isAccepted)
    {
        droppedLogCnt++;
    }
    return pthread_mutex_unlock(&logQueueMutex) == 0 && isAccepted;
}
