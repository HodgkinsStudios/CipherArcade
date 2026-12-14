#include "Emulator.h"
#include "Timing.h"
#include <algorithm>

namespace pacman_core {

u64 Emulator::PacmanTimingFrameCycles() { return PacmanTiming::CpuCyclesPerFrame; }
u64 Emulator::PacmanTimingCyclesPerScanline() { return PacmanTiming::CpuCyclesPerScanline; }
int Emulator::PacmanTimingHorizontalTotal() { return PacmanTiming::HorizontalTotal; }

Emulator::Emulator()
    : rom_loaded_(false), fast_headless_(false), machine_cycle_(0), reset_epoch_cycle_(0), frame_counter_(0),
      next_scanline_cycle_(PacmanTiming::CpuCyclesPerScanline),
      next_vblank_cycle_(PacmanTiming::VblankStartCpuCycle),
      next_frame_cycle_(PacmanTiming::CpuCyclesPerFrame), current_scanline_(1),
      vblank_active_(false), last_watchdog_writes_(0), watchdog_age_vblanks_(0),
      pending_watchdog_reset_(false), watchdog_reset_count_(0), soft_reset_count_(0),
      scheduled_control_sequence_(0), next_scheduled_control_cycle_(~u64(0)) {
    cpu_.connectBus(&bus_);
    cpu_.connectTimingObserver(this);
    inspection_.attach(this);
    testing_.attach(this);
    bus_.connect(&video_, &audio_, &input_, &inspection_, &cpu_);
}

bool Emulator::installRomSet(const RomSet& candidate, const std::string& sourceLabel,
                             bool requireCanonicalCrc, std::string& error) {
    if (!candidate.hasCanonicalPacmanLayout()) {
        error = "ROM set loaded, but the canonical Pac-Man files are incomplete. Expected pacman.6e/6f/6h/6j, pacman.5e/5f and all four PROMs.";
        return false;
    }
    if (!candidate.validatePacmanCompatible(error)) return false;
    if (requireCanonicalCrc && !candidate.validateCanonicalPacman(error)) return false;

    const std::vector<u8> program = candidate.assembledProgramROM();
    if (program.size() != 0x4000) {
        error = "Pac-Man program ROMs did not assemble to 16 KiB.";
        return false;
    }

    rom_set_ = candidate;
    if (!bus_.installProgramROM(program)) {
        error = "Internal error installing program ROM.";
        return false;
    }
    video_.setGraphicsROM(rom_set_.assembledGraphicsROM());
    if (rom_set_.paletteProm()) video_.setPalettePROM(rom_set_.paletteProm()->data);
    if (rom_set_.colorLookupProm()) video_.setColorPROM(rom_set_.colorLookupProm()->data);
    if (rom_set_.waveformProm()) audio_.setWaveformPROM(rom_set_.waveformProm()->data);

    rom_loaded_ = true;
    resetMachineState(false, true);
    inspection_.onRomLoaded(sourceLabel);
    error.clear();
    return true;
}

bool Emulator::loadRomSet(const std::string& path, std::string& error) {
    RomSet candidate;
    if (!candidate.load(path, error)) return false;
    return installRomSet(candidate, path, false, error);
}

bool Emulator::loadVerifiedMemory(const std::vector<RomMemoryFile>& files, std::string& error) {
    RomSet candidate;
    if (!candidate.loadMemory(files, "CipherArcade verified archive", error)) return false;
    return installRomSet(candidate, candidate.sourcePath(), true, error);
}

bool Emulator::cloneLoadedRomSetFrom(const Emulator& other, std::string& error) {
    if (!other.rom_loaded_) {
        error = "Source emulator has no ROM set loaded.";
        return false;
    }
    return installRomSet(other.rom_set_, other.rom_set_.sourcePath(), false, error);
}

void Emulator::initializeColdScheduler() {
    machine_cycle_ = 0;
    reset_epoch_cycle_ = 0;
    frame_counter_ = 0;
    current_scanline_ = 1;
    next_scanline_cycle_ = PacmanTiming::CpuCyclesPerScanline;
    next_vblank_cycle_ = PacmanTiming::VblankStartCpuCycle;
    next_frame_cycle_ = PacmanTiming::CpuCyclesPerFrame;
    vblank_active_ = false;

    // Scanline 0 starts at cycle 0. Snapshot it immediately; later visible
    // scanlines are captured by the T-state scheduler at 192T intervals.
    if (rom_loaded_ && !fast_headless_) {
        video_.renderScanline(0, bus_.videoRam(), bus_.colorRam(),
                              bus_.spriteRam(), bus_.spriteCoords());
    }
}

void Emulator::resetMachineState(bool watchdogReset, bool coldPowerOn) {
    const u64 savedWatchdogResets = watchdog_reset_count_;

    cpu_.reset();
    if (coldPowerOn) {
        bus_.powerOnReset();
        video_.reset();
        audio_.reset();
        input_.reset();
        watchdog_reset_count_ = 0;
        soft_reset_count_ = 0;
        scheduled_controls_.clear();
        scheduled_control_sequence_ = 0;
        next_scheduled_control_cycle_ = ~u64(0);
        initializeColdScheduler();
    } else {
        // The board oscillator/raster continues through RESET. Static RAM,
        // cabinet switches, WSG registers/phase and the current raster cache are
        // physical state outside the Z80 core and are intentionally preserved.
        // The LS259 output latch itself is reset, which disables IRQ/sound and
        // clears flip-screen; Bus::reset() propagates those output levels.
        bus_.reset();
        reset_epoch_cycle_ = machine_cycle_;
        if (watchdogReset) watchdog_reset_count_ = savedWatchdogResets;
        else ++soft_reset_count_;
    }

    // PROM contents are physical devices and survive every reset. audio_.reset()
    // intentionally keeps the PROM, but reinstall it here as an invariant.
    if (rom_set_.waveformProm()) audio_.setWaveformPROM(rom_set_.waveformProm()->data);

    last_watchdog_writes_ = bus_.watchdogWrites();
    watchdog_age_vblanks_ = 0;
    pending_watchdog_reset_ = false;
    inspection_.onReset();
}

void Emulator::reset() { resetMachineState(false, false); }
void Emulator::powerCycle() { if (rom_loaded_) resetMachineState(false, true); }

EmulatorRuntimeStateSnapshot Emulator::captureRuntimeStateSnapshot() const {
    EmulatorRuntimeStateSnapshot s;
    s.rom_loaded = rom_loaded_;
    s.cpu = cpu_.captureState();
    s.bus = bus_.captureState();
    s.audio = audio_.captureCoreState();
    s.input = input_.captureState();

    s.machine_cycle = machine_cycle_;
    s.reset_epoch_cycle = reset_epoch_cycle_;
    s.frame_counter = frame_counter_;
    s.next_scanline_cycle = next_scanline_cycle_;
    s.next_vblank_cycle = next_vblank_cycle_;
    s.next_frame_cycle = next_frame_cycle_;
    s.current_scanline = current_scanline_;
    s.vblank_active = vblank_active_;

    s.last_watchdog_writes = last_watchdog_writes_;
    s.watchdog_age_vblanks = watchdog_age_vblanks_;
    s.pending_watchdog_reset = pending_watchdog_reset_;
    s.watchdog_reset_count = watchdog_reset_count_;
    s.soft_reset_count = soft_reset_count_;
    s.scheduled_control_sequence = scheduled_control_sequence_;
    s.scheduled_controls.clear();
    s.scheduled_controls.reserve(scheduled_controls_.size());
    for (std::size_t i = 0; i < scheduled_controls_.size(); ++i) {
        EmulatorScheduledControlSnapshot e;
        e.cycle = scheduled_controls_[i].cycle;
        e.control = scheduled_controls_[i].control;
        e.pressed = scheduled_controls_[i].pressed;
        e.sequence = scheduled_controls_[i].sequence;
        s.scheduled_controls.push_back(e);
    }
    return s;
}

bool Emulator::restoreRuntimeStateSnapshot(const EmulatorRuntimeStateSnapshot& s) {
    if (!rom_loaded_ || !s.rom_loaded) return false;

    input_.restoreState(s.input);
    bus_.restoreState(s.bus);
    cpu_.restoreState(s.cpu);
    audio_.restoreCoreState(s.audio);

    machine_cycle_ = s.machine_cycle;
    reset_epoch_cycle_ = s.reset_epoch_cycle;
    frame_counter_ = s.frame_counter;
    next_scanline_cycle_ = s.next_scanline_cycle;
    next_vblank_cycle_ = s.next_vblank_cycle;
    next_frame_cycle_ = s.next_frame_cycle;
    current_scanline_ = s.current_scanline;
    vblank_active_ = s.vblank_active;

    last_watchdog_writes_ = s.last_watchdog_writes;
    watchdog_age_vblanks_ = s.watchdog_age_vblanks;
    pending_watchdog_reset_ = s.pending_watchdog_reset;
    watchdog_reset_count_ = s.watchdog_reset_count;
    soft_reset_count_ = s.soft_reset_count;
    scheduled_control_sequence_ = s.scheduled_control_sequence;
    scheduled_controls_.clear();
    scheduled_controls_.reserve(s.scheduled_controls.size());
    for (std::size_t i = 0; i < s.scheduled_controls.size(); ++i) {
        ScheduledControl e;
        e.cycle = s.scheduled_controls[i].cycle;
        e.control = s.scheduled_controls[i].control;
        e.pressed = s.scheduled_controls[i].pressed;
        e.sequence = s.scheduled_controls[i].sequence;
        scheduled_controls_.push_back(e);
    }
    next_scheduled_control_cycle_ = scheduled_controls_.empty() ? ~u64(0) : scheduled_controls_.front().cycle;

    // Framebuffer/raster buffers are presentation caches, not board-visible
    // state. Rebuild a coherent image from restored RAM instead of storing more
    // than half a megabyte in every rewind checkpoint.
    if (!fast_headless_)
        video_.render(bus_.videoRam(), bus_.colorRam(), bus_.spriteRam(), bus_.spriteCoords());
    return true;
}

EmulatorStateSnapshot Emulator::captureStateSnapshot() const {
    EmulatorStateSnapshot s;
    s.rom_loaded = rom_loaded_;
    s.cpu = cpu_.captureState();
    s.bus = bus_.captureState();
    s.video = video_.captureState();
    s.audio = audio_.captureState();
    s.input = input_.captureState();

    s.machine_cycle = machine_cycle_;
    s.reset_epoch_cycle = reset_epoch_cycle_;
    s.frame_counter = frame_counter_;
    s.next_scanline_cycle = next_scanline_cycle_;
    s.next_vblank_cycle = next_vblank_cycle_;
    s.next_frame_cycle = next_frame_cycle_;
    s.current_scanline = current_scanline_;
    s.vblank_active = vblank_active_;

    s.last_watchdog_writes = last_watchdog_writes_;
    s.watchdog_age_vblanks = watchdog_age_vblanks_;
    s.pending_watchdog_reset = pending_watchdog_reset_;
    s.watchdog_reset_count = watchdog_reset_count_;
    s.soft_reset_count = soft_reset_count_;
    s.scheduled_control_sequence = scheduled_control_sequence_;
    s.scheduled_controls.clear();
    s.scheduled_controls.reserve(scheduled_controls_.size());
    for (std::size_t i = 0; i < scheduled_controls_.size(); ++i) {
        EmulatorScheduledControlSnapshot e;
        e.cycle = scheduled_controls_[i].cycle;
        e.control = scheduled_controls_[i].control;
        e.pressed = scheduled_controls_[i].pressed;
        e.sequence = scheduled_controls_[i].sequence;
        s.scheduled_controls.push_back(e);
    }
    return s;
}

bool Emulator::restoreStateSnapshot(const EmulatorStateSnapshot& s) {
    // AI protocol does not support ROM hot-swapping, but keep this guard so a
    // future embedder cannot restore a no-ROM snapshot into a loaded machine.
    if (!rom_loaded_ || !s.rom_loaded) return false;
    input_.restoreState(s.input);
    // Restore the bus first because it reasserts output levels onto attached
    // audio/video devices. Then replace those devices with their exact captured
    // internal state so side effects such as video dirtying cannot perturb the
    // checkpoint.
    bus_.restoreState(s.bus);
    cpu_.restoreState(s.cpu);
    audio_.restoreState(s.audio);
    if (!video_.restoreState(s.video)) return false;

    machine_cycle_ = s.machine_cycle;
    reset_epoch_cycle_ = s.reset_epoch_cycle;
    frame_counter_ = s.frame_counter;
    next_scanline_cycle_ = s.next_scanline_cycle;
    next_vblank_cycle_ = s.next_vblank_cycle;
    next_frame_cycle_ = s.next_frame_cycle;
    current_scanline_ = s.current_scanline;
    vblank_active_ = s.vblank_active;

    last_watchdog_writes_ = s.last_watchdog_writes;
    watchdog_age_vblanks_ = s.watchdog_age_vblanks;
    pending_watchdog_reset_ = s.pending_watchdog_reset;
    watchdog_reset_count_ = s.watchdog_reset_count;
    soft_reset_count_ = s.soft_reset_count;
    scheduled_control_sequence_ = s.scheduled_control_sequence;
    scheduled_controls_.clear();
    scheduled_controls_.reserve(s.scheduled_controls.size());
    for (std::size_t i = 0; i < s.scheduled_controls.size(); ++i) {
        ScheduledControl e;
        e.cycle = s.scheduled_controls[i].cycle;
        e.control = s.scheduled_controls[i].control;
        e.pressed = s.scheduled_controls[i].pressed;
        e.sequence = s.scheduled_controls[i].sequence;
        scheduled_controls_.push_back(e);
    }
    next_scheduled_control_cycle_ = scheduled_controls_.empty() ? ~u64(0) : scheduled_controls_.front().cycle;
    return true;
}

bool Emulator::scheduleControlAtCycle(u64 cycle, TestControl control, bool pressed) {
    if (!rom_loaded_ || cycle < machine_cycle_) return false;
    ScheduledControl event;
    event.cycle = cycle;
    event.control = control;
    event.pressed = pressed;
    event.sequence = ++scheduled_control_sequence_;
    scheduled_controls_.push_back(event);
    std::stable_sort(scheduled_controls_.begin(), scheduled_controls_.end(),
        [](const ScheduledControl& a, const ScheduledControl& b) {
            if (a.cycle != b.cycle) return a.cycle < b.cycle;
            return a.sequence < b.sequence;
        });
    next_scheduled_control_cycle_ = scheduled_controls_.front().cycle;
    if (cycle == machine_cycle_) applyScheduledControlsAtCurrentCycle();
    return true;
}

bool Emulator::scheduleControlAfterCycles(u64 deltaCycles, TestControl control, bool pressed) {
    return scheduleControlAtCycle(machine_cycle_ + deltaCycles, control, pressed);
}

void Emulator::clearScheduledControls() {
    scheduled_controls_.clear();
    next_scheduled_control_cycle_ = ~u64(0);
}

u64 Emulator::nextScheduledControlCycle() const {
    return next_scheduled_control_cycle_;
}

void Emulator::applyScheduledControlsAtCurrentCycle() {
    while (!scheduled_controls_.empty() && scheduled_controls_.front().cycle == machine_cycle_) {
        const ScheduledControl event = scheduled_controls_.front();
        scheduled_controls_.erase(scheduled_controls_.begin());
        testing_.setControl(event.control, event.pressed);
    }
    next_scheduled_control_cycle_ = scheduled_controls_.empty() ? ~u64(0) : scheduled_controls_.front().cycle;
}

void Emulator::serviceWatchdogAtVblank() {
    if (bus_.watchdogWrites() != last_watchdog_writes_) {
        // A write to the watchdog clears/reloads the hardware counter at the
        // write edge. The *next* VBLANK therefore consumes the first of the
        // sixteen counts; it is not a free/grace VBLANK.
        last_watchdog_writes_ = bus_.watchdogWrites();
        watchdog_age_vblanks_ = 0;
    }

    ++watchdog_age_vblanks_;
    if (watchdog_age_vblanks_ >= PacmanTiming::WatchdogVblanks) {
        ++watchdog_reset_count_;
        watchdog_age_vblanks_ = 0;
        pending_watchdog_reset_ = true;
        inspection_.onWatchdogReset();
    }
}

void Emulator::dispatchEventsAtCurrentCycle() {
    // Event priority matters when scanline 0 and frame boundary share the same
    // clock. Finalize/rotate the old frame first, then allow the new line 0 to
    // overwrite raw raster memory for the next frame.
    for (;;) {
        bool didEvent = false;

        if (nextScheduledControlCycle() == machine_cycle_) {
            applyScheduledControlsAtCurrentCycle();
            didEvent = true;
        }

        if (next_frame_cycle_ == machine_cycle_) {
            if (!fast_headless_) video_.finishFrame();
            ++frame_counter_;
            vblank_active_ = false;
            inspection_.onFrame();
            next_frame_cycle_ += PacmanTiming::CpuCyclesPerFrame;
            didEvent = true;
        }

        if (fast_headless_) {
            // Presentation-only scanline callbacks are unnecessary in fast-headless
            // mode. Advance the raster counters arithmetically whenever a real board
            // event is reached so snapshots retain identical timing coordinates.
            if (next_scanline_cycle_ <= machine_cycle_) {
                const u64 count = (machine_cycle_ - next_scanline_cycle_) / PacmanTiming::CpuCyclesPerScanline + 1;
                current_scanline_ = (current_scanline_ + static_cast<int>(count % PacmanTiming::VerticalTotal)) % PacmanTiming::VerticalTotal;
                next_scanline_cycle_ += count * PacmanTiming::CpuCyclesPerScanline;
            }
        } else if (next_scanline_cycle_ == machine_cycle_) {
            if (current_scanline_ < PacmanTiming::VisibleHeight) {
                video_.renderScanline(current_scanline_, bus_.videoRam(), bus_.colorRam(),
                                      bus_.spriteRam(), bus_.spriteCoords());
            }
            current_scanline_ = (current_scanline_ + 1) % PacmanTiming::VerticalTotal;
            next_scanline_cycle_ += PacmanTiming::CpuCyclesPerScanline;
            didEvent = true;
        }

        if (next_vblank_cycle_ == machine_cycle_) {
            vblank_active_ = true;
            // Physical SW8 asserts the board's video-freeze/CPU-WAIT path. It
            // is intended as a diagnostic pause and must not let the watchdog
            // destroy the paused game while the CPU cannot pet it.
            if (!input_.state().video_freeze) serviceWatchdogAtVblank();
            if (bus_.irqEnabled()) cpu_.requestIrq(bus_.interruptVector());
            inspection_.onVblankStart();
            next_vblank_cycle_ += PacmanTiming::CpuCyclesPerFrame;
            didEvent = true;
        }

        if (!didEvent) break;
    }
}

void Emulator::onCpuTStates(int tstates) {
    if (tstates <= 0) return;
    const u64 advance = static_cast<u64>(tstates);

    // Every VBLANK/frame boundary is also a scanline boundary on Pac-Man's
    // fixed raster, so next_scanline_cycle_ is always the earliest unscheduled
    // board event. The overwhelmingly common CPU bus cycle ends before that
    // boundary; handle it with a tiny straight-line fast path.
    u64 nextEvent = fast_headless_ ? std::min(next_frame_cycle_, next_vblank_cycle_) : next_scanline_cycle_;
    if (next_scheduled_control_cycle_ < nextEvent) nextEvent = next_scheduled_control_cycle_;
    const u64 target = machine_cycle_ + advance;
    if (target < nextEvent) {
        if (!fast_headless_) audio_.tick(tstates);
        machine_cycle_ = target;
        return;
    }

    u64 remaining = advance;

    while (remaining != 0) {
        nextEvent = fast_headless_ ? std::min(next_frame_cycle_, next_vblank_cycle_) : next_scanline_cycle_;
        if (next_scheduled_control_cycle_ < nextEvent) nextEvent = next_scheduled_control_cycle_;
        const u64 target = machine_cycle_ + remaining;
        const u64 stop = target < nextEvent ? target : nextEvent;
        const u64 delta = stop - machine_cycle_;
        if (delta != 0) {
            if (!fast_headless_) audio_.tick(static_cast<int>(delta));
            machine_cycle_ += delta;
            remaining -= delta;
        }

        if (machine_cycle_ == nextEvent) {
            dispatchEventsAtCurrentCycle();
            continue;
        }
        break;
    }
}

int Emulator::stepInstruction() {
    if (!rom_loaded_) return 0;

    if (input_.state().video_freeze) {
        // SW8 is a hardware freeze line, not a memory-mapped input. Hold the
        // Z80 at its current instruction while the master timing, raster and
        // Namco WSG continue to run. Advancing to the next scanline/scheduled
        // edge keeps the pause cheap while preserving event timing.
        u64 nextEvent = next_scanline_cycle_;
        if (next_scheduled_control_cycle_ < nextEvent) nextEvent = next_scheduled_control_cycle_;
        if (nextEvent <= machine_cycle_) {
            dispatchEventsAtCurrentCycle();
            nextEvent = next_scanline_cycle_;
            if (next_scheduled_control_cycle_ < nextEvent) nextEvent = next_scheduled_control_cycle_;
        }
        u64 delta = nextEvent > machine_cycle_ ? nextEvent - machine_cycle_ : 1;
        if (delta > 0x7fffffffULL) delta = 0x7fffffffULL;
        onCpuTStates(static_cast<int>(delta));
        return static_cast<int>(delta);
    }

    const u16 pc = cpu_.registers().pc;
    const int cycles = cpu_.step();
    if (cycles <= 0) return cycles;
    if (inspection_.traceInstructions()) inspection_.onInstruction(pc, cpu_.lastOpcode(), cycles);

    // The watchdog edge itself is now timestamped exactly at VBLANK. Applying
    // RESET is deferred until the current instruction boundary so the CPU core
    // is never destructively reset from inside its own timing callback.
    if (pending_watchdog_reset_) resetMachineState(true, false);
    return cycles;
}

void Emulator::runFrame() {
    if (!rom_loaded_) return;
    const u64 target = frame_counter_ + 1;
    while (rom_loaded_ && frame_counter_ < target) {
        if (stepInstruction() <= 0) break;
    }
}

void Emulator::runFrames(u64 count) {
    for (u64 i = 0; i < count && rom_loaded_; ++i) runFrame();
}

} // namespace pacman_core
