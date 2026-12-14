#pragma once
#include "Types.h"

namespace board_scramble {

// Konami Scramble clocks. Main board timing follows the 18.432 MHz video
// master divided by 6. The raster timing used by the original hardware is
// 50,688 main-Z80 T-states per frame, i.e. exactly 16.5 ms / 60.606060... Hz.
struct ScrambleTiming {
    static const u64 MainCpuHz = 3072000;
    // Current schematic-derived MAME model uses the 14.318181 MHz Konami
    // sound crystal. The audio Z80 and both AY-3-8910s are clocked at /8.
    static const u64 SoundCrystalHz = 14318181;
    static const u64 SoundClockDivider = 8;
    static const u64 AudioSampleRate = 192000;
    static const u64 MainCyclesPerFrame = 50688;
    // Galaxian/Scramble watchdog is configured for 8 VBLANKs in current MAME.
    static const u32 WatchdogVblanks = 8;
    static const u64 FramePeriodNanoseconds = 16500000;
    static const int RasterWidth = 256;
    static const int RasterHeight = 256;
    static const int VisibleY0 = 16;
    static const int VisibleHeight = 224;
    static double frameRateHz() { return 3072000.0 / 50688.0; }
    static double soundClockHz() { return static_cast<double>(SoundCrystalHz) / static_cast<double>(SoundClockDivider); }
    static u64 soundCyclesForMainCycles(u64 mainCycles) {
        // Compute floor(mainCycles * SoundCrystalHz / (MainCpuHz*8))
        // without overflowing the 64-bit multiply during long sessions.
        const u64 denominator=MainCpuHz*SoundClockDivider;
        const u64 whole=mainCycles/denominator;
        const u64 remainder=mainCycles%denominator;
        return whole*SoundCrystalHz+(remainder*SoundCrystalHz)/denominator;
    }
};

} // namespace board_scramble
