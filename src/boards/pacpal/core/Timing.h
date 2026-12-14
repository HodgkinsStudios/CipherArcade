// Created by Jacob Hodgkins
#pragma once
namespace board_pacpal {
struct SuperPacTiming {
    // Namco Super Pac-Man / Pac & Pal master timing.  Keeping every derived
    // clock in one place prevents CPU, video, audio and frontend pacing from
    // silently drifting apart when one subsystem is edited.
    enum {
        MasterClockHz = 18432000,
        PixelClockHz = MasterClockHz / 3,
        CpuClockHz = MasterClockHz / 12,
        HTotal = 384,
        VTotal = 264,
        VBlankStartLine = 224,
        CyclesPerLine = HTotal / 4,
        CyclesPerFrame = CyclesPerLine * VTotal,
        AudioClockDivider = 8,
        AudioInternalHz = CpuClockHz / AudioClockDivider,
        AudioSamplesPerFrame = CyclesPerFrame / AudioClockDivider,
        IoCommandDelayCycles = 77,
        FramePeriodNanoseconds = 16500000
    };
    static double frameRateHz() { return double(PixelClockHz) / double(HTotal * VTotal); }
};
}
