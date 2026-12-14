#pragma once

namespace board_tetris {

struct TetrisTiming {
    static constexpr int MasterClockHz = 14318181;
    static constexpr int CpuDivider = 8;
    static constexpr int PixelDivider = 2;
    static constexpr int CyclesPerScanline = 114; // 456 pixels / (8/2)
    static constexpr int TotalScanlines = 262;
    static constexpr int VisibleScanlines = 240;
    static constexpr int FrameCycles = CyclesPerScanline * TotalScanlines;
    // MAME's unconfigured watchdog_timer_device defaults to three seconds.
    // Round upward to the first 6502/POKEY clock at or after that deadline.
    static constexpr unsigned long long WatchdogCycles =
        (static_cast<u64>(MasterClockHz) * 3u + CpuDivider - 1u) / CpuDivider;

    static double cpuHz() { return static_cast<double>(MasterClockHz) / CpuDivider; }
    static double frameRateHz() { return cpuHz() / FrameCycles; }
};

} // namespace board_tetris
