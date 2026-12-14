#pragma once

namespace board_missilecommand {

struct MissileTiming {
    static constexpr unsigned MasterClockHz = 10000000u;
    static constexpr unsigned PixelClockHz = 5000000u;
    static constexpr unsigned PokeyClockHz = 1250000u;
    static constexpr int HorizontalTotal = 320;
    static constexpr int VisibleWidth = 256;
    static constexpr int VerticalTotal = 256;
    static constexpr int VisibleTop = 25;
    static constexpr int VisibleBottom = 255;
    static constexpr int NativeWidth = 256;
    static constexpr int NativeHeight = 231; // scanlines 25..255 inclusive
    static constexpr int FullNativeHeight = 256;
    static constexpr int CpuCyclesPerNormalScanline = 80; // master/8
    static constexpr int CpuCyclesPerSlowScanline = 40;   // master/16 for V>=224
    static constexpr int NormalScanlines = 224;
    static constexpr int SlowScanlines = 32;
    static constexpr int CpuCyclesPerFrame = NormalScanlines * CpuCyclesPerNormalScanline +
                                             SlowScanlines * CpuCyclesPerSlowScanline;
    static constexpr long long FramePeriodNanoseconds =
        (1000000000LL * HorizontalTotal * VerticalTotal) / PixelClockHz;
    static double frameRateHz() {
        return static_cast<double>(PixelClockHz) /
               static_cast<double>(HorizontalTotal * VerticalTotal);
    }
};

} // namespace board_missilecommand
