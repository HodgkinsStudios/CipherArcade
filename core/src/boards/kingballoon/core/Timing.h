#pragma once
#include "Types.h"
namespace board_kingballoon {
struct KingBallTiming {
    static const u64 MasterClockHz=18432000ULL;
    static const u64 PixelClockHz=MasterClockHz/3;      // 6.144 MHz
    static const u64 MainCpuClockHz=PixelClockHz/2;    // 3.072 MHz
    static const u64 SoundCpuClockHz=2500000ULL;       // 5 MHz / 2
    static const u64 AudioSampleRateHz=192000ULL;
    static const int HorizontalTotal=384;
    static const int VerticalTotal=264;
    static const int VisibleWidth=256;
    static const int VisibleHeight=224;
    static const int VisibleYStart=16;
    static const int VisibleYEnd=240;
    static const u64 MainCyclesPerScanline=192;
    static const u64 MainCyclesPerFrame=MainCyclesPerScanline*VerticalTotal; // 50,688
    static const u64 VblankStartCycle=MainCyclesPerScanline*VisibleYEnd;     // line 240
    static const int WatchdogVblanks=8;
    static double frameRateHz(){return double(PixelClockHz)/double(HorizontalTotal*VerticalTotal);}
};
}
