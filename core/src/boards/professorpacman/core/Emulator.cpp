#include "Emulator.h"
#include "Timing.h"
#include "../rom/EmbeddedProfessorPacROM.h"
#include <limits>
namespace board_professorpacman {

Emulator::Emulator()
    : rom_loaded_(false), master_tick_(0), next_scanline_tick_(ProfessorPacTiming::MasterTicksPerScanline),
      irq_clear_tick_(std::numeric_limits<u64>::max()), frame_counter_(0), scanline_event_(1),
      last_watchdog_kicks_(0), watchdog_age_vblanks_(0) {
    cpu_.connectBus(&bus_);
    cpu_.connectTimingObserver(this);
    bus_.connect(&video_, &audio_, &input_, &cpu_);
}

bool Emulator::installRomSet(const RomSet& candidate, std::string& error) {
    if (!candidate.hasProfessorPacLayout()) { error="Professor Pac-Man set is incomplete (pps1-pps9, ppq1-ppq14 and the ten supplied PLS153A dumps are required)."; return false; }
    if (!candidate.validateProfessorPac(error)) return false;
    const std::vector<u8> main=candidate.assembledMainROM();
    const std::vector<u8> banks=candidate.assembledBanksROM();
    const std::vector<u8> questions=candidate.assembledQuestionROM();
    if (!bus_.installROMs(main,banks,questions)) { error="Internal Professor Pac-Man ROM assembly/install failure."; return false; }
    rom_set_=candidate; rom_loaded_=true; resetDevices(true); error.clear(); return true;
}

bool Emulator::loadRomSet(const std::string& path, std::string& error) {
    RomSet candidate; if (!candidate.load(path,error)) return false; return installRomSet(candidate,error);
}
bool Emulator::loadEmbeddedRomSet(std::string& error) {
    RomSet candidate; if (!loadEmbeddedProfessorPacROM(candidate,error)) return false; return installRomSet(candidate,error);
}

void Emulator::resetDevices(bool cold) {
    cpu_.reset();
    if (cold) {
        bus_.powerOnReset(); video_.reset(true); audio_.reset(); input_.reset();
        master_tick_=0; next_scanline_tick_=ProfessorPacTiming::MasterTicksPerScanline;
        irq_clear_tick_=std::numeric_limits<u64>::max();
        frame_counter_=0; scanline_event_=1;
    } else {
        bus_.reset(); video_.reset(false); audio_.reset(); input_.releaseMomentaryInputs();
    }
    last_watchdog_kicks_=bus_.watchdogKicks(); watchdog_age_vblanks_=0;
}
void Emulator::reset() { if (rom_loaded_) resetDevices(false); }
void Emulator::powerCycle() { if (rom_loaded_) resetDevices(true); }

void Emulator::rasterEvent() {
    // MAME's Astrocade timer starts at raw scanline 1. At each boundary it first
    // finalizes the previous visible scanline, then evaluates the interrupt line.
    if (scanline_event_ >= 1 && scanline_event_ <= ProfessorPacTiming::VisibleHeight)
        video_.renderScanline(scanline_event_-1, bus_.vblankRegister());

    int astrocadeLine=scanline_event_-22;
    if (astrocadeLine < 0) astrocadeLine += ProfessorPacTiming::VerticalTotal;
    if (astrocadeLine == bus_.interruptScanline() && (bus_.interruptEnable() & 0x08)) {
        cpu_.requestIrq(bus_.interruptVector());

        // Astrocade interrupt enable bit 2 selects the line duration.  In
        // pulse mode the IRQ exists for one CPU T-state; in hold mode the
        // external clear timer releases an unacknowledged IRQ at the end of
        // vertical blank.  An interrupt acknowledge can clear it earlier.
        if (bus_.interruptEnable() & 0x04) {
            irq_clear_tick_ = master_tick_ + ProfessorPacTiming::MasterTicksPerCpuTState;
        } else {
            const u64 scanlinesToRawZero = static_cast<u64>(
                (ProfessorPacTiming::VerticalTotal - scanline_event_) % ProfessorPacTiming::VerticalTotal);
            const u64 lines = scanlinesToRawZero ? scanlinesToRawZero
                                                  : ProfessorPacTiming::VerticalTotal;
            irq_clear_tick_ = master_tick_ + lines * ProfessorPacTiming::MasterTicksPerScanline;
        }
    }

    if (scanline_event_ == 0) {
        ++frame_counter_; video_.finishFrame();
        if (bus_.watchdogKicks()!=last_watchdog_kicks_) {
            last_watchdog_kicks_=bus_.watchdogKicks(); watchdog_age_vblanks_=0;
        } else if (++watchdog_age_vblanks_ >= ProfessorPacTiming::WatchdogVblanks) {
            // Reset line does not power-cycle static RAM or the raster oscillator.
            cpu_.reset(); bus_.reset(); video_.reset(false); audio_.reset(); input_.releaseMomentaryInputs();
            watchdog_age_vblanks_=0; last_watchdog_kicks_=bus_.watchdogKicks();
        }
    }
    scanline_event_=(scanline_event_+1)%ProfessorPacTiming::VerticalTotal;
}

void Emulator::clearScheduledIrq() {
    cpu_.clearIrq();
    irq_clear_tick_ = std::numeric_limits<u64>::max();
}

void Emulator::onCpuTStates(int tstates) {
    if (tstates<=0) return;
    audio_.tick(tstates);
    const u64 target=master_tick_+static_cast<u64>(tstates)*ProfessorPacTiming::MasterTicksPerCpuTState;

    // Process timer edges in chronological order.  If a stale IRQ clear and
    // a new raster edge coincide, clear the old line first so the new edge
    // remains observable at the next Z80 instruction boundary.
    while (true) {
        const u64 nextEvent = std::min(next_scanline_tick_, irq_clear_tick_);
        if (nextEvent > target) break;
        master_tick_ = nextEvent;
        if (irq_clear_tick_ == nextEvent) clearScheduledIrq();
        if (next_scanline_tick_ == nextEvent) {
            rasterEvent();
            next_scanline_tick_ += ProfessorPacTiming::MasterTicksPerScanline;
        }
    }
    master_tick_=target;
}
int Emulator::stepInstruction() { return rom_loaded_ ? cpu_.step() : 0; }
void Emulator::runFrame() { runFrames(1); }
void Emulator::runFrames(u64 count) {
    if (!rom_loaded_ || count == 0) return;
    const u64 target = frame_counter_ + count;
    while (frame_counter_ < target) { if (cpu_.step() <= 0) break; }
}

} // namespace board_professorpacman
