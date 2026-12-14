#include "Emulator.h"
#include "Timing.h"
#include "../rom/EmbeddedTetrisROM.h"

namespace board_tetris {

Emulator::Emulator()
    : audio_(), input_(), bus_(audio_, input_), cpu_(bus_), video_(),
      rom_loaded_(false), machine_cycle_(0), next_scanline_cycle_(TetrisTiming::CyclesPerScanline),
      next_frame_cycle_(TetrisTiming::FrameCycles), frame_counter_(0), current_scanline_(0),
      vblank_active_(false), irq_line_(false), watchdog_armed_(false),
      watchdog_pending_reset_(false), watchdog_deadline_cycle_(0), watchdog_reset_count_(0) {
    cpu_.setCycleCallback(&Emulator::cpuCycleThunk, this);
}

void Emulator::cpuCycleThunk(void* user) {
    static_cast<Emulator*>(user)->onCpuCycle();
}

void Emulator::onCpuCycle() {
    advanceBoard(1);
}

bool Emulator::loadEmbeddedRomSet(std::string& error) {
    std::vector<u8> program, tiles;
    if (!loadEmbeddedTetrisROM(program, tiles, error)) return false;
    bus_.installProgramROM(program);
    video_.setTileROM(tiles);
    rom_loaded_ = true;
    resetMachine(true);
    return true;
}

void Emulator::resetMachine(bool coldPowerOn, bool preserveTimeline) {
    input_.releaseMomentaryInputs();
    audio_.reset();
    bus_.reset(coldPowerOn);
    video_.reset();

    if (!preserveTimeline) {
        machine_cycle_ = 0;
        next_scanline_cycle_ = TetrisTiming::CyclesPerScanline;
        next_frame_cycle_ = TetrisTiming::FrameCycles;
        frame_counter_ = 0;
        current_scanline_ = 0;
        vblank_active_ = false;
        watchdog_reset_count_ = 0;
    } else {
        // A watchdog soft reset does not rewind scheduler/screen time.
        vblank_active_ = current_scanline_ >= TetrisTiming::VisibleScanlines;
    }

    irq_line_ = false;
    watchdog_armed_ = false;
    watchdog_pending_reset_ = false;
    watchdog_deadline_cycle_ = 0;
    bus_.setVblank(vblank_active_);
    cpu_.setIRQ(false);
    cpu_.reset(); // seven real NMOS reset bus cycles advance board time
}

void Emulator::reset() {
    if (!rom_loaded_) return;
    // Frontend Reset behaves like a machine reset while retaining EEPROM.
    resetMachine(false);
}

void Emulator::scanlineEntered(int scanline) {
    current_scanline_ = scanline;
    vblank_active_ = scanline >= TetrisTiming::VisibleScanlines;
    bus_.setVblank(vblank_active_);

    // Atari's 32V interrupt callback starts at scanline 48 and then advances
    // in 32-line steps modulo 256: 48,80,...,240,16,48...
    if (scanline < 256 && ((scanline - 16) & 31) == 0) {
        if ((scanline != 16 || frame_counter_ > 0) &&
            (scanline == 16 || scanline == 48 || scanline == 80 || scanline == 112 ||
             scanline == 144 || scanline == 176 || scanline == 208 || scanline == 240)) {
            irq_line_ = (scanline & 32) != 0;
            cpu_.setIRQ(irq_line_);
        }
    }
}

void Emulator::advanceBoard(int cycles) {
    const u64 oldCycle = machine_cycle_;
    machine_cycle_ += static_cast<u64>(cycles);
    audio_.tick(cycles);

    if (bus_.consumeWatchdogStrobe()) {
        watchdog_armed_ = true;
        watchdog_deadline_cycle_ = machine_cycle_ + static_cast<u64>(TetrisTiming::WatchdogCycles);
    }
    if (watchdog_armed_ && machine_cycle_ >= watchdog_deadline_cycle_) {
        watchdog_armed_ = false;
        watchdog_pending_reset_ = true;
    }

    while (next_scanline_cycle_ <= machine_cycle_) {
        const u64 completed = next_scanline_cycle_ / TetrisTiming::CyclesPerScanline;
        const int scanline = static_cast<int>(completed % TetrisTiming::TotalScanlines);
        scanlineEntered(scanline);
        next_scanline_cycle_ += TetrisTiming::CyclesPerScanline;
    }
    (void)oldCycle;

    if (bus_.consumeIRQAck()) {
        irq_line_ = false;
        cpu_.setIRQ(false);
    }
}

int Emulator::stepInstruction() {
    if (!rom_loaded_) return 0;
    // M6502 emits every functional and dummy NMOS bus cycle through its
    // cycle callback, so board/POKEY/scanline time advances inside step().
    const int cycles = cpu_.step();
    if (watchdog_pending_reset_) {
        ++watchdog_reset_count_;
        resetMachine(false, true);
    }
    return cycles;
}

void Emulator::runFrame() {
    if (!rom_loaded_) return;
    const u64 target = next_frame_cycle_;
    while (machine_cycle_ < target && !cpu_.halted()) stepInstruction();
    next_frame_cycle_ += TetrisTiming::FrameCycles;
    ++frame_counter_;
    video_.render(bus_.videoRAM(), bus_.paletteRAM());
}

void Emulator::runFrames(u64 count) {
    while (count--) runFrame();
}

} // namespace board_tetris
