#include "logger/logger_port.h"

#include <inttypes.h>
#include <stddef.h>
#include <stdio.h>
#include <time.h>

int main(void)
{
    uint64_t timeMs = 0;
    LogTimeBase timeBase = LOG_TIME_UNAVAILABLE;

    if (GetLogTime(NULL, &timeBase) || GetLogTime(&timeMs, NULL) || GetLogTime(NULL, NULL))
    {
        fprintf(stderr, "FAIL: invalid output pointer accepted\n");
        return 1;
    }

    time_t before = time(NULL);

    if (before < 0 || !GetLogTime(&timeMs, &timeBase))
    {
        fprintf(stderr, "FAIL: failed to read system time\n");
        return 1;
    }

    time_t after = time(NULL);

    if (after < before || timeBase != LOG_TIME_UNIX || timeMs / UINT64_C(1000) < (uint64_t)before ||
        timeMs / UINT64_C(1000) > (uint64_t)after)
    {
        fprintf(stderr, "FAIL: invalid Unix timestamp or time base\n");
        return 1;
    }

    printf("PASS: timeMs=%" PRIu64 ", timeBase=%d, NULL checks\n", timeMs, (int)timeBase);

    return 0;
}
