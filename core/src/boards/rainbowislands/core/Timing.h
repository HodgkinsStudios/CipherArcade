#pragma once
#include "Types.h"
namespace board_rainbowislands {
struct RainbowTiming {
 static const u64 MainCpuHz=8000000ULL;
 static const u64 SoundCpuHz=4000000ULL;
 static const u64 YmClockHz=4000000ULL;
 static const u64 AudioSampleRateHz=62500ULL;
 static const u64 FrameRateNumerator=60ULL;
 static const u64 FrameRateDenominator=1ULL;
 static double frameRateHz(){ return double(FrameRateNumerator)/double(FrameRateDenominator); }
};
}
