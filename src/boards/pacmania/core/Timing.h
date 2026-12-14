#pragma once

namespace board_pacmania {

// Kept under the historical PacmanTiming name so the retained frontend does
// not need a machine-specific timing interface. Values are Namco System 1.
struct PacmanTiming {
    static const int MasterClockHz = 49152000;
    static const int PixelClockHz = MasterClockHz / 8;
    static const int CpuClockHz = MasterClockHz / 32;
    static const int McuInputClockHz = MasterClockHz / 8;
    static const int McuCycleClockHz = McuInputClockHz / 4;
    static const int HorizontalTotal = 384;
    static const int VerticalTotal = 264;
    static const int CpuCyclesPerScanline = 96;
    static const int McuCyclesPerScanline = 96;
    static const int AudioInternalRate = 192000;
    static double frameRateHz() {
        return static_cast<double>(PixelClockHz) /
               static_cast<double>(HorizontalTotal * VerticalTotal);
    }
};

} // namespace board_pacmania
