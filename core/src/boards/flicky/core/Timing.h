#pragma once

namespace board_flicky {
struct FlickyTiming {
    static const int MainCpuHz = 4000000;
    static const int SoundCpuHz = 4000000;
    static const int PixelClockHz = 10000000;
    static const int HorizontalTotal = 640;
    static const int VerticalTotal = 260;
    static const int VisibleWidth = 512;
    static const int VisibleHeight = 224;
    static const int CpuCyclesPerScanline = 256; // 640 * 4MHz / 10MHz
    static const int CpuCyclesPerFrame = CpuCyclesPerScanline * VerticalTotal; // 66560
    static const int VblankStartCycle = CpuCyclesPerScanline * VisibleHeight;
    static const long long FramePeriodNanoseconds = 16640000LL; // exact 640*260 / 10 MHz
    static double frameRateHz() { return double(PixelClockHz) / double(HorizontalTotal * VerticalTotal); }
};
}
