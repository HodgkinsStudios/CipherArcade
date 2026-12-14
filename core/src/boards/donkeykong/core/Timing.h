#pragma once
#include "Types.h"
namespace board_donkeykong {
struct DonkeyKongTiming {
    static const u64 MasterClockHz = 61440000ULL;
    static const u64 CpuClockHz = MasterClockHz / 5ULL / 4ULL; // 3.072 MHz
    static const u64 PixelClockHz = MasterClockHz / 10ULL;     // 6.144 MHz
    static const u64 AudioSampleRateHz = 192000ULL;
    static const u64 CpuCyclesPerAudioSample = CpuClockHz / AudioSampleRateHz; // 16
    static const int HorizontalTotal = 384;
    static const int VerticalTotal = 264;
    static const int VisibleRawWidth = 256;
    static const int VisibleRawTop = 16;
    static const int VisibleRawBottom = 239;
    static const int VisibleRawHeight = 224;
    static const u64 CpuCyclesPerScanline = HorizontalTotal / 2; // 192
    static const u64 CpuCyclesPerFrame = CpuCyclesPerScanline * VerticalTotal; // 50688
    static const u64 VblankStartCpuCycle = CpuCyclesPerScanline * 240ULL;
    static const u64 AudioSamplesPerFrame = CpuCyclesPerFrame / CpuCyclesPerAudioSample;
    static double frameRateHz() {
        return static_cast<double>(PixelClockHz) /
               static_cast<double>(HorizontalTotal * VerticalTotal);
    }
};
} // namespace board_donkeykong
