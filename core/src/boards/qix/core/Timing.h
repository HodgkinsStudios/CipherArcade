#pragma once
namespace board_qix {
struct QixTiming {
    static constexpr int PixelClockHz = 5000000;
    static constexpr int CpuClockHz = 1250000;
    static constexpr int AudioCpuClockHz = 921600;
    static constexpr int HorizontalTotal = 328;
    static constexpr int VerticalTotal = 273;
    static constexpr int VisibleWidth = 256;
    static constexpr int VisibleHeight = 256;
    static constexpr int CpuCyclesPerFrame = HorizontalTotal * VerticalTotal / 4; // 22386
    static constexpr long long FramePeriodNs =
        (1000000000LL * HorizontalTotal * VerticalTotal) / PixelClockHz; // 17,908,800
    static double frameRateHz() { return double(PixelClockHz) / double(HorizontalTotal * VerticalTotal); }
};
}
