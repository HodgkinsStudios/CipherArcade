#pragma once

// Created by Jacob Hodgkins

namespace board_qbert {

struct QBertTiming {
    static const int CpuClockHz = 5000000;
    static const int PixelClockHz = 5000000;
    static const int HorizontalTotal = 318;
    static const int VisibleWidth = 256;
    static const int VerticalTotal = 256;
    static const int VisibleHeight = 240;
    static const int CpuCyclesPerFrame = HorizontalTotal * VerticalTotal; // clocks are both 5 MHz
    static const int VblankStartCpuCycle = HorizontalTotal * VisibleHeight;

    static double frameRateHz() {
        return static_cast<double>(PixelClockHz) /
               static_cast<double>(HorizontalTotal * VerticalTotal);
    }
};

} // namespace board_qbert
