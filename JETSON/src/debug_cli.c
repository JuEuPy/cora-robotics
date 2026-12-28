#include "debug_cli.h"
#include "logger/logger.h"
#include "logger/logger_port.h"

#include <ctype.h>
#include <inttypes.h>
#include <stdio.h>
#include <string.h>

#define CLI_COMMAND_MAX_LEN 127U
#define LOG_MODULE "debug_cli"

typedef enum
{
    CLI_READ_OK = 0,
    CLI_READ_EOF,
    CLI_READ_ERROR,
    CLI_READ_INVALID
} CliReadResult;

static CliReadResult ReadCommand(char *commandBuf)
{
    size_t commandLen = 0;
    bool isInvalid = false;
    int character = 0;

    while ((character = getchar()) != '\n' && character != EOF)
    {
        if (character == '\0' || commandLen >= CLI_COMMAND_MAX_LEN)
        {
            isInvalid = true;
            continue;
        }

        commandBuf[commandLen++] = (char)character;
    }

    commandBuf[commandLen] = '\0';

    if (ferror(stdin))
    {
        return CLI_READ_ERROR;
    }

    if (isInvalid)
    {
        return CLI_READ_INVALID;
    }

    if (character == EOF && commandLen == 0)
    {
        return CLI_READ_EOF;
    }

    return CLI_READ_OK;
}

static char *TrimCommand(char *commandBuf)
{
    while (isspace((unsigned char)*commandBuf))
    {
        commandBuf++;
    }

    char *commandEnd = commandBuf + strlen(commandBuf);

    while (commandEnd > commandBuf && isspace((unsigned char)commandEnd[-1]))
    {
        commandEnd--;
    }

    *commandEnd = '\0';
    return commandBuf;
}

static void PrintHelp(void)
{
    puts("Commands:");
    puts("  help        Show available commands");
    puts("  time        Show current log timestamp");
    puts("  log comm    Generate a test transmission log");
    puts("  log call    Generate a test function entry log");
    puts("  log error   Generate a test general error log");
    puts("  log rx-error Generate a test receive error without seq");
    puts("  exit, quit  Exit the debug CLI");
}

static void PrintLogTime(void)
{
    uint64_t timeMs = 0;
    LogTimeBase timeBase = LOG_TIME_UNAVAILABLE;

    if (!GetLogTime(&timeMs, &timeBase))
    {
        fputs("Failed to read system time\n", stderr);
        return;
    }

    printf("timeMs=%" PRIu64 ", timeBase=%d (Unix)\n", timeMs, (int)timeBase);
}

static void TestCommLog(void)
{
    const LogPacketInfo packet = {
        .linkId = "debug_test", .direction = LOG_DIR_TX, .hasPktType = true, .pktType = 0x21U, .hasSeq = true, .seq = 7U};
    LOG_COMM(&packet, "debug_comm_test");
}

static void TestCallLog(void)
{
    LOG_CALL(LOG_PHASE_ENTER);
}

static void TestErrorLog(void)
{
    LOG_ERROR(NULL, "debug_error_test: \"quote\" \\ path\nnext");
}

static void TestRxErrorLog(void)
{
    const LogPacketInfo packet = {.linkId = "debug_test", .direction = LOG_DIR_RX};
    LOG_ERROR(&packet, "debug_rx_header_incomplete");
}

int RunDebugCli(void)
{
    char commandBuf[CLI_COMMAND_MAX_LEN + 1U] = {0};

    puts("CORA Jetson Debug CLI");
    PrintHelp();

    while (true)
    {
        fputs("cora> ", stdout);
        if (fflush(stdout) != 0)
        {
            return 1;
        }

        const CliReadResult readResult = ReadCommand(commandBuf);

        if (readResult == CLI_READ_EOF)
        {
            break;
        }
        if (readResult == CLI_READ_ERROR)
        {
            fputs("Failed to read CLI input\n", stderr);
            return 1;
        }
        if (readResult == CLI_READ_INVALID)
        {
            puts("Invalid command or command too long");
            continue;
        }

        const char *command = TrimCommand(commandBuf);

        if (command[0] == '\0')
        {
            continue;
        }
        if (strcmp(command, "help") == 0)
        {
            PrintHelp();
        }
        else if (strcmp(command, "time") == 0)
        {
            PrintLogTime();
        }
        else if (strcmp(command, "log comm") == 0)
        {
            TestCommLog();
            puts("Test log requested");
        }
        else if (strcmp(command, "log call") == 0)
        {
            TestCallLog();
            puts("Test log requested");
        }
        else if (strcmp(command, "log error") == 0)
        {
            TestErrorLog();
            puts("Test log requested");
        }
        else if (strcmp(command, "log rx-error") == 0)
        {
            TestRxErrorLog();
            puts("Test log requested");
        }
        else if (strcmp(command, "exit") == 0 || strcmp(command, "quit") == 0)
        {
            break;
        }
        else
        {
            puts("Unknown command. Type 'help'.");
        }
    }

    puts("CLI closed.");
    return 0;
}
