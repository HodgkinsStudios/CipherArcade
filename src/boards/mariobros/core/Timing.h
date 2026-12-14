#pragma once
#include "Types.h"
namespace board_mariobros {
struct MarioTiming {
    static const u64 CpuClockHz = 4000000ULL;
    static const u64 DmaClockHz = 4000000ULL;
    static const u64 PixelClockHz = 6000000ULL;
    static const u64 AudioSampleRateHz = 192000ULL;
    static const int HorizontalTotal = 384;
    static const int VerticalTotal = 264;
    static const int VisibleXStart = 0;
    static const int VisibleXEnd = 256;
    static const int VisibleYStart = 16;
    static const int VisibleYEnd = 240;
    static const int VisibleWidth = 256;
    static const int VisibleHeight = 224;
    static const u64 CpuCyclesPerScanline = 256ULL;
    static const u64 CpuCyclesPerFrame = CpuCyclesPerScanline * VerticalTotal;
    // 384 * 264 pixels at a 6 MHz pixel clock = exactly 16.896 ms/frame.
    static const u64 FramePeriodNanoseconds =
        (static_cast<u64>(HorizontalTotal) * static_cast<u64>(VerticalTotal) * 1000000000ULL) / PixelClockHz;
    static const u64 VblankStartCpuCycle = CpuCyclesPerScanline * VisibleYEnd;
    static double frameRateHz() {
        return static_cast<double>(PixelClockHz) /
               static_cast<double>(HorizontalTotal * VerticalTotal);
    }
};
}
