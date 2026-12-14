#pragma once

namespace board_frogger {

struct FroggerTiming {
    static const int MainCpuHz = 3072000;             // 18.432 MHz / 6
    static const int SoundClockNumerator = 14318181; // Konami 14.318181 MHz crystal
    static const int SoundCpuDivider = 8;            // Z80 + AY clock
    static const int HorizontalHz = 16000;
    static const int VerticalTotal = 264;
    static const int VisibleLines = 224;
    static const int MainCyclesPerFrame = 50688;      // 3.072 MHz / (16000/264)
    static const int MainCyclesToVBlank = 46080;      // line 240 of 264
    static const int AudioSampleHz = 192000;
    static double frameRateHz() { return 16000.0 / 264.0; }
};

} // namespace board_frogger
