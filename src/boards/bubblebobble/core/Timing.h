#pragma once
#include "Types.h"
namespace board_bubblebobble {
// Taito Bubble Bobble (1986) board timing from the 24 MHz master crystal.
struct BubbleTiming {
    static const u64 MasterClockHz = 24000000ULL;
    static const u64 CpuClockHz = MasterClockHz / 4;       // main/sub Z80: 6 MHz
    static const u64 SoundCpuClockHz = MasterClockHz / 8; // sound Z80: 3 MHz
    static const u64 PixelClockHz = MasterClockHz / 4;    // 6 MHz
    static const u64 McuCrystalHz = 4000000ULL;            // MC6801U4 external crystal
    static const u64 McuEffectiveClockHz = McuCrystalHz / 4;
    // Host PCM rate is intentionally independent of emulated chip clocks. 48 kHz
    // avoids the former 4x oversampling cost while Yamaha timers continue to tick
    // from exact 3 MHz sound-board cycles.
    static const u64 AudioSampleRateHz = 48000ULL;
    static const int HorizontalTotal = 384;
    static const int VerticalTotal = 264;
    static const int VisibleWidth = 256;
    static const int VisibleHeight = 224;
    static const int VBlankStartLine = 240;
    static const int VBlankEndLine = 16; // VBLANK is high at 240..263 and 0..15
    static const u64 CpuCyclesPerScanline = HorizontalTotal; // pixel clock == main CPU clock
    static const u64 SoundCyclesPerScanline = HorizontalTotal / 2;
    static const u64 McuCyclesPerScanline = 64; // 1 MHz / 15.625 kHz HSync
    static const u64 CpuCyclesPerFrame = CpuCyclesPerScanline * VerticalTotal; // 101,376
    static const u64 SoundCyclesPerFrame = SoundCyclesPerScanline * VerticalTotal; // 50,688
    static double frameRateHz() {
        return static_cast<double>(PixelClockHz) / static_cast<double>(HorizontalTotal * VerticalTotal);
    }
};
}
