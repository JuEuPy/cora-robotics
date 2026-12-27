#include <array>
#include <cstdint>
#include <iostream>

#ifndef __aarch64__
#error "Expected an AArch64 compiler"
#endif

int main()
{
    constexpr std::array<std::uint8_t, 2> sampleBytes = {0x34U, 0x12U};
    const auto [low, high] = sampleBytes;
    if ((low | (high << 8U)) != 0x1234)
    {
        return 1;
    }

    std::cout << "C++17 AArch64 PASS\n";
    return 0;
}
