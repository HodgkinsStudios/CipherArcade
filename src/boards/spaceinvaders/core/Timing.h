#pragma once
#include "Types.h"
namespace invemu {
struct SpaceInvadersTiming {
    // Midway 8080 video hardware: 19.968 MHz master, CPU / 10, pixel / 4.
    // 320 master pixel clocks per scanline and 262 scanlines per frame.
    static const u64 MasterClockHz = 19968000ULL;
    static const u64 CpuClockHz = MasterClockHz / 10ULL;      // 1,996,800 Hz
    static const u64 PixelClockHz = MasterClockHz / 4ULL;     // 4,992,000 Hz
    static const u64 HorizontalTotal = 320ULL;
    static const u64 VerticalTotal = 262ULL;
    static const u64 CpuCyclesPerScanline = 128ULL;
    static const u64 CpuCyclesPerFrame = CpuCyclesPerScanline * VerticalTotal; // 33,536
    static const u64 Rst1Scanline = 96ULL;
    static const u64 Rst2Scanline = 224ULL;
    static const u64 Rst1ToRst2Cycles = (Rst2Scanline - Rst1Scanline) * CpuCyclesPerScanline; // 16,384
    static const u64 Rst2ToRst1Cycles = (VerticalTotal - Rst2Scanline + Rst1Scanline) * CpuCyclesPerScanline; // 17,152
    static const u64 FirstRst1Cycle = Rst1Scanline * CpuCyclesPerScanline; // 12,288 from reset beam origin
    // PCB #739 watchdog timeout: 255 exact raster frame periods.
    static const u64 WatchdogFrames = 255ULL;
    static const u64 WatchdogTimeoutCycles = WatchdogFrames * CpuCyclesPerFrame;
    static const u64 AudioSampleRateHz = 192000ULL;
    static double frameRateHz() { return double(PixelClockHz) / double(HorizontalTotal * VerticalTotal); }
};
}
