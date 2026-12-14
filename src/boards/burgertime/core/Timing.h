#pragma once
namespace board_burgertime {
struct BurgerTimeTiming {
    static constexpr int MainClockHz=1500000;
    static constexpr int AudioCpuClockHz=500000;
    static constexpr int AyClockHz=1500000;
    static constexpr int PixelClockHz=6000000;
    static constexpr int HTotal=384;
    static constexpr int VTotal=272;
    static constexpr int MainCyclesPerScanline=96;
    static constexpr int MainCyclesPerFrame=26112;
    static double frameRateHz(){return double(PixelClockHz)/double(HTotal*VTotal);}
};
}
