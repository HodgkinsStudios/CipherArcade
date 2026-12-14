#pragma once

#include "Types.h"

namespace board_naughtymouse {

// Original Pac-Man board timing constants.  Keep all derived clocks here so
// CPU, video, sound, watchdog and test tooling share one timebase.
struct PacmanTiming {
    static const u64 MasterClockHz = 18432000ULL;
    static const u64 CpuClockHz = MasterClockHz / 6;       // 3.072 MHz
    static const u64 PixelClockHz = MasterClockHz / 3;     // 6.144 MHz
    static const u64 WsgClockHz = CpuClockHz / 32;         // 96 kHz hardware clock

    // MAME oversamples the PROM WSG to 192 kHz.  Because this is an exact
    // integer divisor of the CPU clock, one generated sample = 16 CPU T-states.
    static const u64 AudioSampleRateHz = 192000ULL;
    static const u64 CpuCyclesPerAudioSample = CpuClockHz / AudioSampleRateHz; // 16

    static const int HorizontalTotal = 384;
    static const int VerticalTotal = 264;
    static const int VisibleWidth = 288;
    static const int VisibleHeight = 224;
    static const int WatchdogVblanks = 16;

    // CPU clock is exactly half the pixel clock on this board.
    static const u64 CpuCyclesPerScanline = HorizontalTotal / 2; // 192
    static const u64 CpuCyclesPerFrame = CpuCyclesPerScanline * VerticalTotal; // 50,688
    static const u64 VblankStartCpuCycle = CpuCyclesPerScanline * VisibleHeight; // 43,008
    static const u64 AudioSamplesPerFrame = CpuCyclesPerFrame / CpuCyclesPerAudioSample; // 3,168
    // This board happens to have an exact 16.5 ms frame period. Keep the host
    // presentation lock on the same integer-derived timebase rather than
    // recomputing the period through floating point in the frontend.
    static const u64 FramePeriodNanoseconds =
        (CpuCyclesPerFrame * 1000000000ULL) / CpuClockHz; // 16,500,000 ns

    static double frameRateHz() {
        return static_cast<double>(PixelClockHz) /
               static_cast<double>(HorizontalTotal * VerticalTotal);
    }
};

} // namespace board_naughtymouse
