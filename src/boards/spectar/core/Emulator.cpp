#include "Emulator.h"
#include "Timing.h"
#include "../rom/EmbeddedSpectarROM.h"

namespace board_spectar {

Emulator::Emulator() : rom_loaded_(false),machine_cycle_(0),frame_count_(0),
    next_vblank_cycle_(SpectarTiming::VblankStartCpuCycle),
    next_frame_cycle_(SpectarTiming::CpuCyclesPerFrame) {
    cpu_.connectBus(&bus_);
    bus_.connect(&cpu_,&input_,&audio_);
}

bool Emulator::loadEmbeddedRomSet(std::string& error) {
    if (!loadEmbeddedSpectarROM(bus_,error)) return false;
    rom_loaded_=true;
    reset();
    return true;
}

void Emulator::reset() {
    if (!rom_loaded_) return;
    input_.reset(); audio_.reset(); bus_.resetMachineState(); video_.reset();
    cpu_.reset();
    machine_cycle_=0; frame_count_=0;
    next_vblank_cycle_=SpectarTiming::VblankStartCpuCycle;
    next_frame_cycle_=SpectarTiming::CpuCyclesPerFrame;
    video_.render(bus_);
}

void Emulator::runFrameInternal(bool renderVideo) {
    if (!rom_loaded_ || cpu_.jammed()) return;
    const u64 wantedFrame = frame_count_ + 1;
    while (frame_count_ < wantedFrame && !cpu_.jammed()) {
        const int cycles=cpu_.step();
        if (cycles<=0) break;
        const u64 before=machine_cycle_;
        machine_cycle_ += static_cast<u64>(cycles);
        audio_.advanceCycles(cycles);

        if (before < next_vblank_cycle_ && machine_cycle_ >= next_vblank_cycle_) {
            bus_.vblankInterrupt();
            next_vblank_cycle_ += SpectarTiming::CpuCyclesPerFrame;
        }
        if (before < next_frame_cycle_ && machine_cycle_ >= next_frame_cycle_) {
            if (renderVideo) video_.render(bus_);
            ++frame_count_;
            next_frame_cycle_ += SpectarTiming::CpuCyclesPerFrame;
        }
    }
}

void Emulator::runFrame() { runFrameInternal(true); }
void Emulator::runFrameWithoutVideo() { runFrameInternal(false); }

void Emulator::runFrames(u64 frames) {
    if (frames == 0) return;
    while (frames--) runFrameInternal(false);
    video_.render(bus_);
}

} // namespace board_spectar
