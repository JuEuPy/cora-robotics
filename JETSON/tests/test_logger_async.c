#include "logger/logger.h"
#include "logger/logger_port.h"

#include <pthread.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#define TEST_THREAD_COUNT 4U
#define TEST_LOG_COUNT 32U
#define TEST_MESSAGE_SIZE_BYTES 64U
#define TEST_OVERSIZE_BYTES 1024U
#define LOG_MODULE "test_logger_async"

typedef struct LogTestContextTag
{
    unsigned int threadIdx;
    bool isSuccessful;
} LogTestContext;

static void *GenerateLogs(void *arg)
{
    LogTestContext *context = arg;
    char linkId[TEST_MESSAGE_SIZE_BYTES] = {0};
    const int linkLen = snprintf(linkId, sizeof(linkId), "test-link-%u", context->threadIdx);
    if (linkLen < 0 || (size_t)linkLen >= sizeof(linkId))
    {
        return NULL;
    }

    const LogPacketInfo packet = {.linkId = linkId, .direction = LOG_DIR_RX};
    for (unsigned int i = 0; i < TEST_LOG_COUNT; i++)
    {
        char message[TEST_MESSAGE_SIZE_BYTES] = {0};
        const int messageLen = snprintf(message, sizeof(message), "thread-%u-log-%u", context->threadIdx, i);
        if (messageLen < 0 || (size_t)messageLen >= sizeof(message))
        {
            return NULL;
        }

        LOG_ERROR(&packet, message);
        memset(message, 'x', sizeof(message));
    }

    memset(linkId, 'x', sizeof(linkId));
    context->isSuccessful = true;
    return NULL;
}

int main(void)
{
    if (!InitLogger("async-test"))
    {
        return 1;
    }

    pthread_t threads[TEST_THREAD_COUNT];
    LogTestContext contexts[TEST_THREAD_COUNT] = {0};
    size_t threadCount = 0;
    for (size_t i = 0; i < TEST_THREAD_COUNT; i++)
    {
        contexts[i].threadIdx = (unsigned int)i;
        if (pthread_create(&threads[i], NULL, GenerateLogs, &contexts[i]) != 0)
        {
            break;
        }
        threadCount++;
    }

    bool isSuccessful = threadCount == TEST_THREAD_COUNT;
    for (size_t i = 0; i < threadCount; i++)
    {
        if (pthread_join(threads[i], NULL) != 0)
        {
            return 1;
        }
        if (!contexts[i].isSuccessful)
        {
            isSuccessful = false;
        }
    }

    if (!DeinitLogger() || !isSuccessful)
    {
        return 1;
    }

    /* Oversize records must be rejected without writing a partial string. */
    if (!InitLogger("async-test"))
    {
        return 1;
    }
    char message[TEST_OVERSIZE_BYTES] = {0};
    memset(message, 'x', sizeof(message) - 1U);
    LogRecord record = {
        .logType = LOG_TYPE_ERROR, .deviceId = "async-test", .module = LOG_MODULE, .function = __func__, .message = message};
    const bool isAccepted = WriteLog(&record);
    const bool isDrained = DeinitLogger();
    if (isAccepted || isDrained)
    {
        return 1;
    }

    puts("PASS: asynchronous producers, drain and oversize rejection");
    return 0;
}
