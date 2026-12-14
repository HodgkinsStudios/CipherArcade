#pragma once
// Created by Jacob Hodgkins
#include "Types.h"
namespace board_donkeykong3 {
struct DonkeyKongTiming {
    static const u64 MasterClockHz = 61440000ULL;
    // Donkey Kong 3 replaced the DK/DK Jr. 3.072 MHz main CPU clock with an
    // 8 MHz crystal divided by two. The video/DMA clocks remain in the DK family.
    static const u64 CpuClockHz = 4000000ULL;
    static const u64 DmaClockHz = MasterClockHz / 5ULL / 4ULL; // 3.072 MHz
    static const u64 PixelClockHz = MasterClockHz / 10ULL;     // 6.144 MHz
    static const u64 AudioSampleRateHz = 192000ULL;
    // RP2A03/2A03 clock = NTSC colorburst / 2 = 315/176 MHz.
    // Relative to the 4 MHz main clock this is exactly 315/704.
    static const u64 Rp2A03RatioNum = 315ULL;
    static const u64 Rp2A03RatioDen = 704ULL;
    static const int HorizontalTotal = 384;
    static const int VerticalTotal = 264;
    static const int VisibleRawWidth = 256;
    static const int VisibleRawTop = 16;
    static const int VisibleRawBottom = 239;
    static const int VisibleRawHeight = 224;
    // 384 / 6.144 MHz = 62.5 us; at 4 MHz that is exactly 250 T-states.
    static const u64 CpuCyclesPerScanline = 250ULL;
    static const u64 CpuCyclesPerFrame = CpuCyclesPerScanline * VerticalTotal; // 66000
    static const u64 VblankStartCpuCycle = CpuCyclesPerScanline * 240ULL;       // 60000
    static const u64 AudioSamplesPerFrame = 3168ULL; // 192 kHz / 60.606060...
    static double frameRateHz() {
        return static_cast<double>(PixelClockHz) /
               static_cast<double>(HorizontalTotal * VerticalTotal);
    }
};
} // namespace board_donkeykong3
