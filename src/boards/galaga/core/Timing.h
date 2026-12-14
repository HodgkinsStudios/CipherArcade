#pragma once
#include "Types.h"
namespace board_galaga {
struct GalagaTiming {
    static const u64 MasterClockHz = 18432000ULL;
    static const u64 CpuClockHz = MasterClockHz / 6;       // 3.072 MHz, all three Z80s
    static const u64 PixelClockHz = MasterClockHz / 3;     // 6.144 MHz
    static const u64 WsgClockHz = CpuClockHz / 32;         // 96 kHz Namco WSG clock
    static const u64 AudioSampleRateHz = 192000ULL;        // deterministic 2x WSG oversampling
    static const u64 CpuCyclesPerAudioSample = CpuClockHz / AudioSampleRateHz; // 16
    static const int HorizontalTotal = 384;
    static const int VerticalTotal = 264;
    static const int VisibleRawWidth = 288;
    static const int VisibleRawHeight = 224;
    static const u64 CpuCyclesPerScanline = HorizontalTotal / 2; // 192
    static const u64 CpuCyclesPerFrame = CpuCyclesPerScanline * VerticalTotal; // 50688
    static const u64 VblankStartCpuCycle = CpuCyclesPerScanline * VisibleRawHeight; // 43008
    static double frameRateHz() {
        return static_cast<double>(PixelClockHz) /
               static_cast<double>(HorizontalTotal * VerticalTotal);
    }
};
}
