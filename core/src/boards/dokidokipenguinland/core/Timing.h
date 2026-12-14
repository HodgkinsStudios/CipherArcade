#pragma once

namespace board_dokidokipenguinland {

struct DokiTiming {
    static const unsigned CpuClockHz = 3579545;
    // The Doki board's 10.738635 MHz VDP crystal is exactly 3x the Z80 clock
    // used by MAME's current driver. Use that crystal as the scheduler master
    // so horizontal VDP events need no rounding to integer Z80 T-states.
    static const unsigned MasterClockHz = 10738635;
    static const unsigned VdpClockHz = MasterClockHz;
    static const unsigned PsgClockHz = 3579545;
    static const unsigned MasterTicksPerCpuTState = 3;
    static const unsigned MasterTicksPerPixel = 2; // TMS9928A pixel clock = XTAL / 2
    static const unsigned HorizontalTotal = 342;
    static const unsigned VerticalTotal = 262;
    static const unsigned CpuCyclesPerScanline = 228;
    static const unsigned CpuCyclesPerFrame = CpuCyclesPerScanline * VerticalTotal; // 59,736
    static const unsigned MasterTicksPerScanline = HorizontalTotal * MasterTicksPerPixel; // 684
    static const unsigned MasterTicksPerFrame = MasterTicksPerScanline * VerticalTotal; // 179,208
    static const unsigned VdpHorizontalDisplayStart = 37;
    static const unsigned VdpVerticalDisplayStart = 40;
    static const unsigned VdpVblankSetLine = VdpVerticalDisplayStart + 193; // raw line 233
    static const unsigned VdpDisplayEventMasterOffset = VdpHorizontalDisplayStart * MasterTicksPerPixel; // 74
    static const unsigned VisibleRawHStart = VdpHorizontalDisplayStart - 12;
    static const unsigned VisibleRawVStart = VdpVerticalDisplayStart - 12;
    static const unsigned VisibleWidth = 280;
    static const unsigned VisibleHeight = 216;
    static const unsigned AudioSampleRate = 192000;

    static double frameRateHz() {
        return static_cast<double>(MasterClockHz) / static_cast<double>(MasterTicksPerFrame);
    }
};

} // namespace board_dokidokipenguinland
