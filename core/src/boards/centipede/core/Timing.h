// Created by Jacob Hodgkins
#pragma once
namespace board_centipede {
struct CentipedeTiming {
    static constexpr int MasterHz = 12096000;
    static constexpr int CpuHz = MasterHz / 8; // 1.512 MHz
    // MAME's Centipede screen model uses 256 timing scanlines at 60 Hz.
    // The original board documentation places HSYNC at 15.75 kHz and the
    // exact vertical divider is historically uncertain; 60 Hz is the stable
    // software timing target used by the reference driver.
    static constexpr int TotalScanlines = 256;
    static constexpr int VisibleScanlines = 240;
    static constexpr int CyclesPerFrame = CpuHz / 60; // 25,200
    static constexpr int NominalCyclesPerHardwareScanline = 96;
    static constexpr double frameRateHz() { return 60.0; }
};
}
