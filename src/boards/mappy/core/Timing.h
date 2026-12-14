// Created by Jacob Hodgkins
#pragma once
#include "Types.h"

namespace board_mappy {

struct MappyTiming {
    static const u64 MasterClockHz = 18432000ULL;
    static const u64 PixelClockHz = MasterClockHz / 3; // 6.144 MHz
    static const u64 CpuClockHz = MasterClockHz / 12;  // 1.536 MHz per 6809
    static const u64 AudioSampleRateHz = 192000ULL;
    static const int HorizontalTotal = 384;
    static const int VerticalTotal = 264;
    static const int VisibleHeight = 224;
    static const u64 CpuCyclesPerScanline = 96ULL;
    static const u64 CpuCyclesPerFrame = CpuCyclesPerScanline * VerticalTotal; // 25,344
    static const u64 AudioSamplesPerFrame = CpuCyclesPerFrame / 8ULL; // 3,168
    static const u32 FrameRateNumerator = 2000;
    static const u32 FrameRateDenominator = 33;

    static double frameRateHz() {
        return static_cast<double>(PixelClockHz) /
               static_cast<double>(HorizontalTotal * VerticalTotal);
    }
};

} // namespace board_mappy
