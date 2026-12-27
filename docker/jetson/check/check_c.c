#include <stdint.h>
#include <stdio.h>

#ifndef __aarch64__
#error "Expected an AArch64 compiler"
#endif

int main(void)
{
    const uint8_t sampleBytes[] = {0x34U, 0x12U};
    const uint16_t sampleValue =
        (uint16_t)(sampleBytes[0] | ((uint16_t)sampleBytes[1] << 8U));

    if (sampleValue != 0x1234U)
    {
        return 1;
    }

    puts("GNU11 AArch64 PASS");
    return 0;
}
