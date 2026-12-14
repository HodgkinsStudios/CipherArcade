#pragma once
#include "Types.h"
#include "SpectarBus.h"
#include "../cpu/M6502.h"
#include "../video/SpectarVideo.h"
#include "../audio/SpectarAudio.h"
#include "../input/SpectarInput.h"
#include <string>

namespace board_spectar {

class Emulator {
public:
    Emulator();
    bool loadEmbeddedRomSet(std::string& error);
    void reset();
    void runFrame();
    void runFrameWithoutVideo();
    void runFrames(u64 frames);
    void renderCurrentFrame() { video_.render(bus_); }

    bool romLoaded() const { return rom_loaded_; }
    SpectarVideo& video() { return video_; }
    const SpectarVideo& video() const { return video_; }
    SpectarAudio& audio() { return audio_; }
    const SpectarAudio& audio() const { return audio_; }
    SpectarInput& input() { return input_; }
    const SpectarInput& input() const { return input_; }
    const M6502& cpu() const { return cpu_; }
    SpectarBus& bus() { return bus_; }
    const SpectarBus& bus() const { return bus_; }
    u64 machineCycles() const { return machine_cycle_; }
    u64 frameCount() const { return frame_count_; }

private:
    M6502 cpu_;
    SpectarBus bus_;
    SpectarVideo video_;
    SpectarAudio audio_;
    SpectarInput input_;
    bool rom_loaded_;
    u64 machine_cycle_;
    u64 frame_count_;
    u64 next_vblank_cycle_;
    u64 next_frame_cycle_;

    void runFrameInternal(bool renderVideo);
};

} // namespace board_spectar
