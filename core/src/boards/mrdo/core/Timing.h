#pragma once
#include "Types.h"

namespace board_mrdo {

struct MrDoTiming {
    static const u64 MainCrystalHz = 8200000ULL;
    static const u64 CpuClockHz = MainCrystalHz / 2ULL;       // 4.1 MHz
    static const u64 VideoCrystalHz = 19600000ULL;
    static const u64 PixelClockHz = VideoCrystalHz / 4ULL;    // 4.9 MHz
    static const u64 AudioSampleRateHz = 192000ULL;

    static const int HorizontalTotal = 312;
    static const int VerticalTotal = 262;
    static const int VisibleXStart = 8;
    static const int VisibleXEnd = 248;   // exclusive
    static const int VisibleYStart = 32;
    static const int VisibleYEnd = 224;   // exclusive
    static const int RawVisibleWidth = VisibleXEnd - VisibleXStart;   // 240
    static const int RawVisibleHeight = VisibleYEnd - VisibleYStart; // 192

    // CPU/pixel clocks are not integer-related. Use a rational frame scheduler:
    // frame CPU T-states = CPU_Hz * HTotal * VTotal / PixelClockHz.
    static double frameRateHz() {
        return static_cast<double>(PixelClockHz) /
               static_cast<double>(HorizontalTotal * VerticalTotal);
    }
    static double cpuCyclesPerFrameExact() {
        return static_cast<double>(CpuClockHz) / frameRateHz();
    }
};

} // namespace board_mrdo
