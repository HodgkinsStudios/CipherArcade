// Created by Jacob Hodgkins

#pragma once
namespace board_digdugii {
struct DigDug2Timing {
    static constexpr int MasterClock = 18432000;
    static constexpr int PixelClock = MasterClock / 3;        // 6.144 MHz
    static constexpr int CpuClock = PixelClock / 4;           // 1.536 MHz
    static constexpr int HorizontalTotal = 384;
    static constexpr int VisibleWidth = 288;
    static constexpr int VerticalTotal = 264;
    static constexpr int VisibleHeight = 224;
    static constexpr int CpuCyclesPerLine = HorizontalTotal / 4; // 96
    static constexpr int CpuCyclesPerFrame = CpuCyclesPerLine * VerticalTotal; // 25344
    static constexpr int VBlankStartCycle = CpuCyclesPerLine * VisibleHeight; // 21504
    static constexpr int NamcoIORunDelayCycles = 77; // nearest CPU cycle to MAME's 50 us timer
    static constexpr long long FramePeriodNanoseconds = 16500000LL; // exact 60.606060... Hz
    static double frameRateHz() {
        return static_cast<double>(PixelClock) /
               static_cast<double>(HorizontalTotal * VerticalTotal);
    }
};
static_assert(DigDug2Timing::CpuClock == 1536000, "Dig Dug II CPU clock mismatch");
static_assert(DigDug2Timing::CpuCyclesPerFrame == 25344, "Dig Dug II frame timing mismatch");
}
