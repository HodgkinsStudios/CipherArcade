#include "Emulator.h"
#include "Timing.h"
#include "../rom/EmbeddedDokiROM.h"
#include <algorithm>
#include <array>

namespace board_dokidokipenguinland {

Emulator::Emulator()
    : rom_loaded_(false), machine_cycle_(0), master_tick_(0), frame_counter_(0),
      next_vdp_event_master_tick_(DokiTiming::VdpDisplayEventMasterOffset),
      next_frame_master_tick_(DokiTiming::MasterTicksPerFrame), raw_scanline_(0) {
    cpu_.connectBus(&bus_);
    cpu_.connectTimingObserver(this);
    bus_.connect(&video_, &audio_, &input_, &cpu_);
}

bool Emulator::loadEmbeddedRomSet(std::string& error) {
    std::array<u8, 0xC000> rom;
    if (!loadEmbeddedDokiROM(rom, error)) return false;
    bus_.installROM(rom);
    rom_loaded_ = true;
    powerCycle();
    error.clear();
    return true;
}

void Emulator::initializeScheduler() {
    machine_cycle_ = 0;
    master_tick_ = 0;
    frame_counter_ = 0;
    raw_scanline_ = 0;
    next_vdp_event_master_tick_ = DokiTiming::VdpDisplayEventMasterOffset;
    next_frame_master_tick_ = DokiTiming::MasterTicksPerFrame;
}

void Emulator::powerCycle() {
    cpu_.reset();
    bus_.powerOnReset();
    video_.reset(true);
    audio_.reset();
    input_.reset();
    initializeScheduler();
    bus_.syncVdpIrq();
}

void Emulator::reset() {
    cpu_.reset();
    bus_.reset();
    video_.reset(false);
    audio_.reset();
    input_.releaseMomentaryInputs();
    initializeScheduler();
    bus_.syncVdpIrq();
}

void Emulator::dispatchEventsThrough(u64 targetMasterTick) {
    // VDP line callbacks are positioned on the 10.738635 MHz master crystal.
    // Pixel 37 is master tick 74, i.e. 24 2/3 Z80 T-states, so keeping the
    // scheduler in master ticks preserves the true ordering relative to CPU
    // I/O cycles instead of rounding each line callback to T-state 25.
    while (next_vdp_event_master_tick_ <= targetMasterTick ||
           next_frame_master_tick_ <= targetMasterTick) {
        if (next_vdp_event_master_tick_ <= next_frame_master_tick_) {
            video_.scanline(raw_scanline_);
            bus_.syncVdpIrq();
            raw_scanline_ = (raw_scanline_ + 1) % DokiTiming::VerticalTotal;
            next_vdp_event_master_tick_ += DokiTiming::MasterTicksPerScanline;
        } else {
            ++frame_counter_;
            next_frame_master_tick_ += DokiTiming::MasterTicksPerFrame;
        }
    }
}

void Emulator::onCpuTStates(int tstates) {
    if (tstates <= 0) return;
    audio_.tick(tstates);

    const u64 deltaMaster = static_cast<u64>(tstates) * DokiTiming::MasterTicksPerCpuTState;
    const u64 targetMaster = master_tick_ + deltaMaster;
    dispatchEventsThrough(targetMaster);
    master_tick_ = targetMaster;
    machine_cycle_ += static_cast<u64>(tstates);
}

int Emulator::stepInstruction() {
    if (!rom_loaded_) return 0;
    return cpu_.step();
}

void Emulator::runFrame() {
    if (!rom_loaded_) return;
    const u64 target = frame_counter_ + 1;
    while (frame_counter_ < target) {
        if (cpu_.step() <= 0) break;
    }
}

void Emulator::runFrames(u64 count) {
    while (count--) runFrame();
}

} // namespace board_dokidokipenguinland
