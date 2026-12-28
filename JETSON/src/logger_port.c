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
#include <sys/stat.h>
#include <time.h>

#define MILLISECONDS_PER_SECOND UINT64_C(1000)
#define NANOSECONDS_PER_MILLISECOND 1000000L
#define NANOSECONDS_PER_SECOND 1000000000L

#define LOG_ROOT_DIR "/log"
#define LOG_JETSON_DIR LOG_ROOT_DIR "/jetson"
#define LOG_STM_DIR LOG_ROOT_DIR "/stm"

static char jetsonLogDir[PATH_MAX] = {0};
static pthread_mutex_t logFileMutex = PTHREAD_MUTEX_INITIALIZER;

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

    if (home == NULL || home[0] != '/')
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

    return fputs("{\"linkId\":", logFile) != EOF && WriteJsonString(logFile, packet->linkId) &&
           fprintf(logFile, ",\"direction\":%d,\"hasPktType\":%s,\"pktType\":", (int)packet->direction,
               packet->hasPktType ? "true" : "false") >= 0 &&
           WriteOptionalUint8(logFile, packet->hasPktType, packet->pktType) &&
           fprintf(logFile, ",\"hasSeq\":%s,\"seq\":", packet->hasSeq ? "true" : "false") >= 0 &&
           WriteOptionalUint8(logFile, packet->hasSeq, packet->seq) &&
           fprintf(logFile, ",\"hasRefSeq\":%s,\"refSeq\":", packet->hasRefSeq ? "true" : "false") >= 0 &&
           WriteOptionalUint8(logFile, packet->hasRefSeq, packet->refSeq) && fputs(",\"refPktType\":", logFile) != EOF &&
           WriteOptionalUint8(logFile, packet->hasRefSeq, packet->refPktType) && fputc('}', logFile) != EOF;
}

static bool WriteRecordJson(FILE *logFile, const LogRecord *record)
{
    return fprintf(logFile, "{\"logType\":%d,\"deviceId\":", (int)record->logType) >= 0 && WriteJsonString(logFile, record->deviceId) &&
           fprintf(logFile, ",\"timeMs\":%" PRIu64 ",\"timeBase\":%d,\"module\":", record->timeMs, (int)record->timeBase) >= 0 &&
           WriteJsonString(logFile, record->module) && fputs(",\"function\":", logFile) != EOF &&
           WriteJsonString(logFile, record->function) &&
           fprintf(logFile, ",\"lineNum\":%" PRIu32 ",\"callPhase\":%d,\"message\":", record->lineNum, (int)record->callPhase) >= 0 &&
           WriteJsonString(logFile, record->message) && fputs(",\"packet\":", logFile) != EOF &&
           WritePacketJson(logFile, &record->packet) && fputs("}\n", logFile) != EOF;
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

bool WriteLog(const LogRecord *record)
{
    if (record == NULL || jetsonLogDir[0] == '\0' || pthread_mutex_lock(&logFileMutex) != 0)
    {
        fputs("Log write unavailable\n", stderr);
        return false;
    }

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

    if (pthread_mutex_unlock(&logFileMutex) != 0)
    {
        isWritten = false;
    }

    if (!isWritten)
    {
        fputs("Log write failed\n", stderr);
    }

    return isWritten;
}
