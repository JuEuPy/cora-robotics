#include "logger/logger.h"

#include <stdio.h>

#ifdef CORA_DEBUG_CLI_ENABLED
#include "debug_cli.h"
#endif

#define DEVICE_ID "jetson-01"

int main(void)
{
    /* Development device ID; replace with device configuration when available. */
    if (!InitLogger(DEVICE_ID))
    {
        fputs("Logger initialization failed\n", stderr);
    }

#ifdef CORA_DEBUG_CLI_ENABLED
    return RunDebugCli();
#else
    /* TODO: Start the normal Jetson application here. */
    return 0;
#endif
}
