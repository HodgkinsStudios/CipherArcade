// Created by Jacob Hodgkins
#pragma once
#include "Types.h"

namespace board_millipede {
struct MillipedeTiming {
    static constexpr u64 MasterClockHz = 12096000ULL;
    static constexpr u64 CpuClockHz = MasterClockHz / 8ULL; // 1.512 MHz
    static constexpr int CpuCyclesPerScanline = 96;
    static constexpr int TotalScanlines = 263;
    static constexpr int VisibleScanlines = 240;
    static constexpr u64 CpuCyclesPerFrame = static_cast<u64>(CpuCyclesPerScanline) * TotalScanlines;
    static double frameRateHz() { return static_cast<double>(CpuClockHz) / static_cast<double>(CpuCyclesPerFrame); }
};
}
