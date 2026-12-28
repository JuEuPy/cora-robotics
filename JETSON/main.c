#include "logger/logger.h"

#include <stdio.h>

#ifdef CORA_DEBUG_CLI_ENABLED
#include "debug_cli.h"
#endif

#define DEVICE_ID "jetson-01"

int main(void)
{
    /* Development device ID; replace with device configuration when available. */
    const bool isLoggerReady = InitLogger(DEVICE_ID);
    if (!isLoggerReady)
    {
        fputs("Logger initialization failed\n", stderr);
    }

#ifdef CORA_DEBUG_CLI_ENABLED
    const int result = RunDebugCli();
#else
    /* TODO: Start the normal Jetson application here. */
    const int result = 0;
#endif

    if (isLoggerReady && !DeinitLogger())
    {
        fputs("Logger shutdown reported errors\n", stderr);
    }
    return result;
}
