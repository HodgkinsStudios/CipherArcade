#include "Emulator.h"
#include "Timing.h"
#include "../rom/EmbeddedFroggerROM.h"

namespace board_frogger {

Emulator::Emulator()
    : sound_timing_(audio_), sound_latch_(0), sound_control_(0),
      rom_loaded_(false), next_frame_cycle_(0), next_vblank_cycle_(0),
      last_watchdog_reads_(0), watchdog_vblanks_without_read_(0), watchdog_resets_(0) {
    main_cpu_.connectBus(&main_bus_);
    sound_cpu_.connectBus(&sound_bus_);
    sound_cpu_.connectTimingObserver(&sound_timing_);
    main_bus_.connect(&input_, &audio_, &sound_cpu_, &sound_latch_, &sound_control_);
    sound_bus_.connect(&audio_, &sound_cpu_, &sound_latch_);
}

bool Emulator::loadEmbeddedRomSet(std::string& error) {
    EmbeddedFroggerROM rom;
    if (!loadEmbeddedFroggerROM(rom, error)) {
        rom_loaded_ = false;
        return false;
    }

    main_bus_.loadProgram(rom.main_program);
    sound_bus_.loadProgram(rom.sound_program);
    video_.setGraphicsROM(rom.graphics);
    video_.setColorPROM(rom.color_prom);
    rom_loaded_ = true;
    reset();
    return true;
}

void Emulator::reset() {
    input_.releaseMomentaryInputs();
    sound_latch_ = 0;
    sound_control_ = 0;
    video_.reset();
    audio_.reset();
    sound_bus_.reset();
    main_bus_.reset();
    main_cpu_.reset();
    sound_cpu_.reset();
    next_frame_cycle_ = FroggerTiming::MainCyclesPerFrame;
    next_vblank_cycle_ = FroggerTiming::MainCyclesToVBlank;
    last_watchdog_reads_ = main_bus_.watchdogReads();
    watchdog_vblanks_without_read_ = 0;
}

void Emulator::synchronizeSoundToMain() {
    // Keep the two Z80s on their actual crystal-derived clock ratio.  A sound
    // instruction can lead by at most one instruction, then waits for main time.
    const u64 numerator = main_cpu_.totalCycles() *
                          static_cast<u64>(FroggerTiming::SoundClockNumerator);
    const u64 denominator = static_cast<u64>(FroggerTiming::MainCpuHz) *
                            static_cast<u64>(FroggerTiming::SoundCpuDivider);
    const u64 soundTarget = numerator / denominator;
    while (sound_cpu_.totalCycles() < soundTarget)
        sound_cpu_.step();
}

void Emulator::runFrame() {
    if (!rom_loaded_)
        return;

    bool vblankIssued = false;
    while (main_cpu_.totalCycles() < next_frame_cycle_) {
        if (!vblankIssued && main_cpu_.totalCycles() >= next_vblank_cycle_) {
            if (main_bus_.irqEnabled())
                main_cpu_.requestNmi();
            vblankIssued = true;
        }
        main_cpu_.step();
        synchronizeSoundToMain();
    }

    // Handle the rare case where the final instruction crosses the VBLANK edge.
    if (!vblankIssued && main_cpu_.totalCycles() >= next_vblank_cycle_) {
        if (main_bus_.irqEnabled())
            main_cpu_.requestNmi();
    }

    video_.render(main_bus_.videoRam(), main_bus_.objectRam(),
                  main_bus_.flipX(), main_bus_.flipY());

    // Galaxian/Frogger hardware uses an eight-VBLANK watchdog. A read from
    // 0x8800-0x8fff resets the counter; if the program stops servicing it,
    // the machine is reset just like the arcade board.
    const u64 watchdogNow = main_bus_.watchdogReads();
    if (watchdogNow != last_watchdog_reads_) {
        last_watchdog_reads_ = watchdogNow;
        watchdog_vblanks_without_read_ = 0;
    } else {
        ++watchdog_vblanks_without_read_;
        if (watchdog_vblanks_without_read_ >= 8u) {
            ++watchdog_resets_;
            reset();
            return;
        }
    }

    next_frame_cycle_ += FroggerTiming::MainCyclesPerFrame;
    next_vblank_cycle_ += FroggerTiming::MainCyclesPerFrame;
}

} // namespace board_frogger
