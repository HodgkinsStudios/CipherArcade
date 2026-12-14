#pragma once
#include "Types.h"
namespace board_professorpacman {
// Professor Pac-Man derives its Astrocade pixel clock from a 14.318181 MHz
// crystal divided by two. Scheduler units are half-pixel crystal ticks so all
// scanline and CPU boundaries remain exact integers: one pixel=2 ticks and one
// Z80 T-state=8 ticks.
struct ProfessorPacTiming {
    static const u64 CrystalHz = 14318181ULL;
    static const int HorizontalTotal = 455;
    static const int VerticalTotal = 262;
    static const int VisibleWidth = 352;
    static const int VisibleHeight = 240;
    static const u64 MasterTicksPerCpuTState = 8ULL;
    static const u64 MasterTicksPerScanline = static_cast<u64>(HorizontalTotal) * 2ULL;
    static const u64 MasterTicksPerFrame = MasterTicksPerScanline * static_cast<u64>(VerticalTotal);
    static const u64 AudioSampleRateHz = 192000ULL;
    static const u32 WatchdogVblanks = 128;
    static double cpuClockHz() { return static_cast<double>(CrystalHz) / 8.0; }
    static double frameRateHz() { return static_cast<double>(CrystalHz) / static_cast<double>(MasterTicksPerFrame); }
};
}
