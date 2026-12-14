#pragma once

#include "Types.h"

namespace board_spectar {

struct SpectarTiming {
    static const u64 MasterClockHz = 11289000ULL;
    static const u64 CpuClockNumerator = 11289000ULL;
    static const u64 CpuClockDenominator = 16ULL;
    static const int HorizontalTotal = 336;
    static const int VerticalTotal = 280;
    static const int VisibleWidth = 256;
    static const int VisibleHeight = 256;
    // One 6502 clock spans 8 pixel clocks on this board.
    static const u64 CpuCyclesPerScanline = 42ULL;
    static const u64 CpuCyclesPerFrame = 11760ULL;
    static const u64 VblankStartCpuCycle = 10752ULL;

    static double cpuClockHz() {
        return static_cast<double>(CpuClockNumerator) / static_cast<double>(CpuClockDenominator);
    }
    static double frameRateHz() {
        return (static_cast<double>(MasterClockHz) / 2.0) /
               static_cast<double>(HorizontalTotal * VerticalTotal);
    }
};

} // namespace board_spectar
