#pragma once
#include "Types.h"
namespace board_kungfumaster {
struct M62Timing {
    static const u64 MasterHz = 18432000ULL;
    static const u64 CpuHz = MasterHz / 6ULL;       // 3.072 MHz
    static const u64 PixelHz = MasterHz / 3ULL;     // 6.144 MHz
    static const int HorizontalTotal = 384;
    static const int VisibleXStart = 128;
    static const int VisibleWidth = 256;
    static const int VerticalTotal = 284;
    static const int VisibleHeight = 256;
    // One Z80 T-state equals two pixel clocks on this board.
    static const u64 CpuCyclesPerScanline = HorizontalTotal / 2; // 192
    static const u64 CpuCyclesPerFrame = CpuCyclesPerScanline * VerticalTotal; // 54528
    static const u64 VblankStartCpuCycle = CpuCyclesPerScanline * VisibleHeight; // 49152
    static double frameRateHz(){ return double(PixelHz) / double(HorizontalTotal * VerticalTotal); }
};
}
