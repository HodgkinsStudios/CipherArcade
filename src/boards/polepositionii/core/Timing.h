#pragma once
#include "Types.h"
namespace board_polepositionii {
struct PolePositionTiming {
    static const u64 MasterClockHz = 24576000ULL;
    static const u64 CpuClockHz = MasterClockHz / 8ULL;      // Z80 and both Z8002: 3.072 MHz
    static const u64 PixelClockHz = MasterClockHz / 4ULL;    // 6.144 MHz
    static const u64 Io06ClockHz = CpuClockHz / 64ULL;        // 48 kHz Namco 06XX base clock
    static const u64 CpuCyclesPerIo06Tick = CpuClockHz / Io06ClockHz; // 64
    static const u64 AdcClockHz = CpuClockHz / 8ULL;           // 384 kHz ADC0804 clock
    static const int AdcConversionClocks = 74;
    static const u64 CpuCyclesPerAdcConversion = (CpuClockHz / AdcClockHz) * AdcConversionClocks; // 592
    static const int HorizontalTotal = 384;
    static const int VerticalTotal = 264;
    static const int VisibleWidth = 256;
    static const int VisibleHeight = 224;
    static const int VisibleYStart = 16;
    static const int VisibleYEnd = 240;
    static const u64 CpuCyclesPerScanline = HorizontalTotal / 2; // 192
    static const u64 CpuCyclesPerFrame = CpuCyclesPerScanline * VerticalTotal; // 50,688
    static double frameRateHz() {
        return static_cast<double>(PixelClockHz) / static_cast<double>(HorizontalTotal * VerticalTotal);
    }
};
}
