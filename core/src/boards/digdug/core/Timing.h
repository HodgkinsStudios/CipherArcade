#pragma once

#include "Types.h"

namespace board_digdug {

struct DigDugTiming {
    static const u64 MasterClockHz = 18432000ULL;
    static const u64 CpuClockHz = MasterClockHz / 6ULL; // 3.072 MHz, all three Z80s
    static const int HorizontalTotal = 384;
    static const int VerticalTotal = 264;
    static const int VisibleWidthRaw = 288;
    static const int VisibleHeightRaw = 224;
    static const int CpuCyclesPerScanline = HorizontalTotal / 2; // CPU clock = pixel clock / 2
    static const int CpuCyclesPerFrame = CpuCyclesPerScanline * VerticalTotal;
    static const int VblankStartScanline = 224;
    static const int AudioSampleRate = 192000;
    static const int CpuCyclesPerAudioSample = static_cast<int>(CpuClockHz / AudioSampleRate); // 16

    static double frameRateHz() {
        return static_cast<double>(CpuClockHz) / static_cast<double>(CpuCyclesPerFrame);
    }
};

// The reused Namco WSG implementation historically referred to PacmanTiming.
// Keep this compatibility alias internal to the common audio core.
typedef DigDugTiming PacmanTiming;

} // namespace board_digdug
