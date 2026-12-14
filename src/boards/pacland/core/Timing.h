#pragma once
#include "Types.h"
namespace board_pacland {
struct PaclandTiming {
    static const u64 MasterClockHz=49152000ULL;
    static const u64 PixelClockHz=MasterClockHz/8;       // 6.144 MHz
    static const u64 CpuClockHz=MasterClockHz/32;        // MC6809E 1.536 MHz
    static const u64 McuClockHz=MasterClockHz/32;        // HD63701 effective E-clock 1.536 MHz
    static const int HorizontalTotal=384, VerticalTotal=264;
    static const int VisibleWidth=288, VisibleHeight=224;
    static const u64 CpuCyclesPerScanline=96;
    static const u64 McuCyclesPerScanline=96;
    static const u64 CpuCyclesPerFrame=25344;
    static const u64 AudioInternalRateHz=192000ULL;
    static const u64 AudioSamplesPerFrame=3168ULL;
    // 101,376 master pixels at 6.144 MHz is exactly 16.5 ms.
    static const u64 FramePeriodNanoseconds=16500000ULL;
    static double frameRateHz(){return static_cast<double>(PixelClockHz)/(HorizontalTotal*VerticalTotal);}
};
}
