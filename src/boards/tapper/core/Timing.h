#pragma once
namespace board_tapper {
struct McrTiming {
    static constexpr unsigned MainCpuHz = 5000000u;
    static constexpr unsigned SoundCpuHz = 2000000u;
    static constexpr unsigned FrameHz = 30u;
    static constexpr unsigned AudioCaptureHz = 192000u;
    static double frameRateHz(){return static_cast<double>(FrameHz);}
};
}
