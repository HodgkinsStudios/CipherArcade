#pragma once
#include "Types.h"

namespace board_berzerk {

struct BerzerkTiming {
    static const u64 MasterClockHz = 10000000ULL;
    static const u64 CpuClockHz = MasterClockHz / 4;   // 2.5 MHz Z80
    static const u64 PixelClockHz = MasterClockHz / 2; // 5 MHz video dot clock
    static const u64 AudioSampleRateHz = 192000ULL;

    static const int HorizontalTotal = 0x140; // 320
    static const int VisibleWidth = 0x100;    // 256
    static const int VerticalTotal = 0x106;   // 262
    // set_raw(... VTOTAL=0x106, VBEND=0x20, VBSTART=0x100): the CRT is
    // visible on lines 0x20..0xff and vertical blank begins at line 0x100.
    static const int VisibleTop = 0x20;       // VBLANK end / first visible line
    static const int VisibleBottom = 0x100;   // VBLANK start / exclusive
    static const int VBlankStart = VisibleBottom;
    static const int VBlankEnd = VisibleTop;
    static const int VisibleHeight = VisibleBottom - VisibleTop; // 224

    // CPU is exactly half the video pixel clock.
    static const u64 CpuCyclesPerScanline = HorizontalTotal / 2; // 160
    static const u64 CpuCyclesPerFrame = CpuCyclesPerScanline * VerticalTotal; // 41,920
    // 320*262 / 5 MHz = exactly 16.768 ms, so no floating-point pacing drift.
    static const u64 FramePeriodNanoseconds =
        (1000000000ULL * HorizontalTotal * VerticalTotal) / PixelClockHz; // 16,768,000

    static double frameRateHz() {
        return static_cast<double>(PixelClockHz) /
               static_cast<double>(HorizontalTotal * VerticalTotal);
    }
};

} // namespace board_berzerk
