// Created by Jacob Hodgkins.
#pragma once

namespace board_galaxian {

struct GalaxianTiming {
    static constexpr int MasterClockHz = 18432000;
    static constexpr int CpuClockHz = 3072000;
    static constexpr int PixelClockHz = 6144000;
    static constexpr int HorizontalTotal = 384;
    static constexpr int VerticalTotal = 264;
    static constexpr int VisibleWidth = 256;
    static constexpr int VisibleHeight = 224;
    static constexpr int VisibleFirstScanline = 16;
    static constexpr int VisibleLastScanline = 239;
    static constexpr int CpuCyclesPerScanline = 192;
    static constexpr int CpuCyclesPerFrame = CpuCyclesPerScanline * VerticalTotal;
    static constexpr int AudioSampleRateHz = 192000;
    // 50,688 CPU T-states at 3.072 MHz = exactly 16.5 ms per frame.
    static constexpr long long FramePeriodNanoseconds = 16500000LL;

    static double frameRateHz() {
        return static_cast<double>(CpuClockHz) / static_cast<double>(CpuCyclesPerFrame);
    }
};

} // namespace board_galaxian
