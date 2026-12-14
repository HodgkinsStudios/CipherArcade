#include "Emulator.h"
namespace board_donkeykong {
namespace {
// 256 active pixels / 2 pixels per Z80 clock. The sprite selection data is
// buffered during active video and rendered into the line buffer during HBLANK.
const u64 HblankStartCpuCycle=128;
}

Emulator::Emulator() : rom_loaded_(false), machine_cycle_(0), frame_counter_(0),
    next_vblank_cycle_(DonkeyKongTiming::VblankStartCpuCycle),
    next_frame_cycle_(DonkeyKongTiming::CpuCyclesPerFrame),
    next_scanline_capture_cycle_(HblankStartCpuCycle), next_scanline_index_(0) {
    cpu_.connectBus(&bus_); cpu_.connectTimingObserver(this);
    bus_.connect(&rom_,&input_,&audio_);
}
bool Emulator::loadEmbeddedRomSet(std::string& error) {
    if (!loadEmbeddedDonkeyKongRomSet(rom_,error)) return false;
    rom_loaded_=true; video_.installRom(&rom_); audio_.installRom(&rom_); powerCycle(); return true;
}
void Emulator::powerCycle() {
    cpu_.reset(); bus_.reset(); input_.reset(); audio_.powerOnReset(); video_.reset();
    machine_cycle_=0; frame_counter_=0;
    next_vblank_cycle_=DonkeyKongTiming::VblankStartCpuCycle;
    next_frame_cycle_=DonkeyKongTiming::CpuCyclesPerFrame;
    next_scanline_capture_cycle_=HblankStartCpuCycle;
    next_scanline_index_=0;
    if (rom_loaded_) video_.render(bus_.videoRam(),bus_.spriteRam(),bus_.paletteBank(),bus_.spriteBank(),bus_.flipScreen());
}

void Emulator::reset() {
    if (!rom_loaded_) { powerCycle(); return; }
    // Hardware/machine reset: reset processors and board-control devices while
    // leaving physical RAM, raster time and DIP switches intact. The frontend
    // separately releases host keys/buttons to avoid sticky controls.
    cpu_.reset();
    bus_.resetFromWatchdog();
    audio_.reset();
}

int Emulator::stepInstruction() {
    if (!rom_loaded_) return 0;
    const int used=cpu_.step();
    if (bus_.watchdogFired()) softResetFromWatchdog();
    return used;
}
void Emulator::runFrame() {
    const u64 target=frame_counter_+1;
    while (rom_loaded_ && frame_counter_<target) stepInstruction();
}
void Emulator::runFrames(u64 n) { while(n--) runFrame(); }

void Emulator::softResetFromWatchdog() {
    // The watchdog resets machine devices, not the cabinet's power supply.
    // In particular, do not clear RAM, reset the monitor/raster clock, reset
    // frame numbering, or change physical controls/DIP switches. MAME's DK
    // machine reset callback is intentionally empty; individual devices reset.
    cpu_.reset();
    bus_.resetFromWatchdog();
    audio_.reset();
    // Keep the completed line buffer/framebuffer. Subsequent scanlines are
    // generated from the preserved video/sprite RAM with reset board latches.
}

void Emulator::captureScanline(int rawScanline) {
    video_.renderScanline(rawScanline,bus_.videoRam(),bus_.spriteRam(),
                          bus_.paletteBank(),bus_.spriteBank(),bus_.flipScreen());
}
void Emulator::handleFrameBoundary() {
    ++frame_counter_;
    // Video is composed line-by-line at HBLANK. The independent MB8884 and
    // analog sound board are clocked continuously in advanceMachineTime().
}

void Emulator::advanceMachineTime(int clocks) {
    if (clocks<=0) return;
    const u64 old=machine_cycle_;
    machine_cycle_+=static_cast<u64>(clocks);
    bus_.clockWatchdog(clocks);
    audio_.advanceCpuClocks(clocks);

    while (next_scanline_capture_cycle_>old && next_scanline_capture_cycle_<=machine_cycle_) {
        captureScanline(next_scanline_index_);
        next_scanline_index_=(next_scanline_index_+1)%DonkeyKongTiming::VerticalTotal;
        next_scanline_capture_cycle_+=DonkeyKongTiming::CpuCyclesPerScanline;
    }
    while (next_vblank_cycle_>old && next_vblank_cycle_<=machine_cycle_) {
        if (bus_.nmiEnabled()) cpu_.requestNmi();
        next_vblank_cycle_+=DonkeyKongTiming::CpuCyclesPerFrame;
    }
    while (next_frame_cycle_>old && next_frame_cycle_<=machine_cycle_) {
        handleFrameBoundary();
        next_frame_cycle_+=DonkeyKongTiming::CpuCyclesPerFrame;
    }
}

void Emulator::onCpuTStates(int tstates) {
    // The 8257 clock is phase-locked to the CPU clock. While the Z80 still owns
    // the bus it can progress through request/arbitration states up to HRQ.
    bus_.clockDmaWhileCpuRuns(tstates);
    advanceMachineTime(tstates);
}

int Emulator::consumeCpuHold() {
    if (!bus_.dmaHoldRequested()) return 0;
    bus_.setDmaHoldAcknowledge(true);
    int held=0;
    // A DK sprite DMA is only a few thousand clocks. The guard protects a bad
    // future register sequence from deadlocking the frontend while preserving
    // deterministic behavior for valid hardware programming.
    const int MaxHoldClocks=65536;
    while (bus_.dmaHoldRequested() && held<MaxHoldClocks) {
        bus_.clockDmaHeldCycle();
        advanceMachineTime(1);
        ++held;
    }
    bus_.setDmaHoldAcknowledge(false);
    return held;
}
} // namespace board_donkeykong
