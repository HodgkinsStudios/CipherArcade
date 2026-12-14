#pragma once
namespace board_saintdragon {
struct SaintDragonTiming {
    static constexpr int MainClockHz = 6000000;
    static constexpr int SoundClockHz = 7000000;
    static constexpr int Ym2151ClockHz = 3500000;
    static constexpr int OkiClockHz = 4000000;
    static constexpr int HorizontalTotal = 406;
    static constexpr int VerticalTotal = 263;
    static constexpr int VisibleWidth = 256;
    static constexpr int VisibleHeight = 224;
    static constexpr int VisibleFirstScanline = 16;
    static constexpr int VisibleLastScanline = 239;
    static constexpr int RasterIrqScanline = 96;
    static constexpr int VblankIrqScanline = 240;
    static constexpr int RteIrqScanline = 16;
    static constexpr int HostAudioRate = 192000;
    static double frameRateHz() {
        return static_cast<double>(MainClockHz) /
               static_cast<double>(HorizontalTotal * VerticalTotal);
    }
};
}
