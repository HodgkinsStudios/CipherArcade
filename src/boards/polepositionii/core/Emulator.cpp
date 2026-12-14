// Created by Jacob Hodgkins
#include "Emulator.h"
#include "Timing.h"
#include <cstdlib>
#include <fstream>
#include <sys/stat.h>
#include <cerrno>
#include <algorithm>

namespace board_polepositionii {

Emulator::Emulator()
    : rom_loaded_(false), machine_cycle_(0), frame_counter_(0), current_scanline_(0),
      next_scanline_cycle_(PolePositionTiming::CpuCyclesPerScanline),
      last_io06_control_(0), io06_cycles_to_edge_(0), io06_read_stretch_(false), io06_timer_state_(false),
      watchdog_reset_pending_(false), watchdog_reset_count_(0) {
    sub_credit_[0] = sub_credit_[1] = 0;
    sub_was_running_[0] = sub_was_running_[1] = false;
    mcu_credit_[0] = mcu_credit_[1] = mcu_credit_[2] = mcu_credit_[3] = 0;
    z80_.connectBus(&bus_);
    z80_.connectTimingObserver(this);
    z8002_[0].connectBus(&bus_.subBus(0));
    z8002_[1].connectBus(&bus_.subBus(1));
    bus_.connect(&video_, &audio_, &input_, &z80_);
    bus_.connectCustom(&namco51_, &namco52_, &namco53_, &namco54_);

    // Pole Position physical 51XX R-port wiring from the current board driver:
    // R0/R1 = DSWB low/high, R2/R3 = IN0 low/high.
    namco51_.setInputCallback([this](int n)->u8 {
        const u8 dswb = input_.dswb();
        const u8 in0 = input_.in0(bus_.autoStart());
        switch (n & 3) {
            case 0: return static_cast<u8>(dswb & 0x0f);
            case 1: return static_cast<u8>((dswb >> 4) & 0x0f);
            case 2: return static_cast<u8>(in0 & 0x0f);
            default:return static_cast<u8>((in0 >> 4) & 0x0f);
        }
    });
    namco51_.setOutputCallback([](u8){ /* coin counters/lockout are cabinet outputs */ });
    namco52_.setOutputCallback([this](u8 value){ audio_.set52ExactOutput(value); });
    namco53_.setSteeringCallback([this]() -> u8 { return input_.steering(); });
    namco53_.setDipCallback([this]() -> u8 { return input_.dswa(); });
    namco54_.setOutputCallback([this](u8 o0,u8 o1,u8 o2){ audio_.set54ExactOutputs(o0,o1,o2); });
}


namespace {
bool ensureDirectory(const std::string& path) {
    if (path.empty()) return false;
    std::string partial;
    std::size_t pos = 0;
    if (path[0] == '/') { partial = "/"; pos = 1; }
    while (pos <= path.size()) {
        const std::size_t slash = path.find('/', pos);
        const std::string part = path.substr(pos, slash == std::string::npos ? std::string::npos : slash - pos);
        if (!part.empty()) {
            if (partial.size() > 1 && partial.back() != '/') partial += '/';
            partial += part;
            if (::mkdir(partial.c_str(), 0755) != 0 && errno != EEXIST) return false;
        }
        if (slash == std::string::npos) break;
        pos = slash + 1;
    }
    return true;
}
}

std::string Emulator::nvramPath() {
    const char* xdg = std::getenv("XDG_CONFIG_HOME");
    std::string base;
    if (xdg && *xdg) base = xdg;
    else {
        const char* home = std::getenv("HOME");
        if (!home || !*home) return std::string();
        base = std::string(home) + "/.config";
    }
    const std::string dir = base + "/PolePositionIIArcade";
    if (!ensureDirectory(dir)) return std::string();
    return dir + "/nvram.bin";
}

void Emulator::loadNvram() {
    const std::string path = nvramPath();
    if (path.empty()) return;
    std::ifstream in(path.c_str(), std::ios::binary);
    if (!in) return;
    std::array<u8,0x800>& nv = bus_.nvram();
    in.read(reinterpret_cast<char*>(nv.data()), static_cast<std::streamsize>(nv.size()));
    if (in.gcount() != static_cast<std::streamsize>(nv.size())) nv.fill(0xff);
}

void Emulator::saveNvram() const {
    if (!rom_loaded_) return;
    const std::string path = nvramPath();
    if (path.empty()) return;
    std::ofstream out(path.c_str(), std::ios::binary | std::ios::trunc);
    if (!out) return;
    const std::array<u8,0x800>& nv = bus_.nvram();
    out.write(reinterpret_cast<const char*>(nv.data()), static_cast<std::streamsize>(nv.size()));
}

Emulator::~Emulator() = default;
bool Emulator::loadEmbeddedRomSet(std::string& error) {
    if (!loadEmbeddedPolePositionIIROM(rom_, error)) return false;
    bus_.installROM(&rom_.maincpu, &rom_.sub1, &rom_.sub2);
    video_.setROM(&rom_);
    audio_.setROM(&rom_);
    namco51_.setProgram(rom_.mcu51);
    namco52_.setProgram(rom_.mcu52);
    namco52_.setSampleROM(&rom_.voice52);
    namco53_.setProgram(rom_.mcu53);
    namco54_.setProgram(rom_.mcu54);
    audio_.set52ExactMode(true);
    audio_.set54ExactMode(true);
    rom_loaded_ = true;
    reset();
    // Host owns persistent state.
    return true;
}

void Emulator::reset() {
    machine_cycle_ = 0;
    frame_counter_ = 0;
    current_scanline_ = 0;
    next_scanline_cycle_ = PolePositionTiming::CpuCyclesPerScanline;
    sub_credit_[0] = sub_credit_[1] = 0;
    sub_was_running_[0] = sub_was_running_[1] = false;
    last_io06_control_ = 0;
    io06_cycles_to_edge_ = 0;
    io06_read_stretch_ = false;
    io06_timer_state_ = false;
    mcu_credit_[0] = mcu_credit_[1] = mcu_credit_[2] = mcu_credit_[3] = 0;
    watchdog_reset_pending_ = false;

    input_.reset();
    video_.reset();
    if (rom_loaded_) video_.setROM(&rom_);
    audio_.reset();
    if (rom_loaded_) audio_.setROM(&rom_);
    audio_.set52ExactMode(true);
    audio_.set54ExactMode(true);
    bus_.reset();
    if (rom_loaded_) bus_.installROM(&rom_.maincpu, &rom_.sub1, &rom_.sub2);

    z80_.reset();
    z8002_[0].reset();
    z8002_[1].reset();
    bus_.setScanline(0);
}

int Emulator::stepInstruction() {
    if (!rom_loaded_) return 0;
    const int used = z80_.step();
    if (watchdog_reset_pending_) { ++watchdog_reset_count_; reset(); }
    return used;
}

void Emulator::runSubCpus(int cycles) {
    for (int n = 0; n < 2; ++n) {
        // A zero write to a CPU's private NVI-enable address clears that
        // CPU's input line immediately.
        if (bus_.takeSubNviClearRequest(n))
            z8002_[n].setInputLine(Z8002::NVI_LINE, 0);

        const bool running = bus_.subRunning(n);
        if (!running) {
            // LS259 Q4/Q5 are physical active-low RESET lines. Re-enter the
            // Z8002 reset state on an asserted transition, then hold it there
            // without consuming emulated cycles until the latch is released.
            if (sub_was_running_[n]) z8002_[n].reset();
            sub_was_running_[n] = false;
            sub_credit_[n] = 0;
            continue;
        }
        sub_was_running_[n] = true;

        sub_credit_[n] += cycles;
        while (sub_credit_[n] > 0) {
            const int used = z8002_[n].step();
            if (used <= 0) break;
            sub_credit_[n] -= used;
        }
    }
}

void Emulator::runCustomMcus(int cycles) {
    if (cycles <= 0) return;
    static const long long MainCyclesPerMcuCycle = 12; // 3.072 MHz / (1.536 MHz / 6)
    const bool reset[4] = {
        namco51_.resetAsserted(), namco52_.resetAsserted(),
        namco53_.resetAsserted(), namco54_.resetAsserted()
    };
    for (int n=0;n<4;++n) mcu_credit_[n] += cycles;
    for (int n=0;n<4;++n) {
        if (reset[n]) { mcu_credit_[n] %= MainCyclesPerMcuCycle; continue; }
        while (mcu_credit_[n] >= MainCyclesPerMcuCycle) {
            int used = 1;
            switch(n) {
                case 0: used=namco51_.step(); break;
                case 1: used=namco52_.step(); break;
                case 2: used=namco53_.step(); break;
                default:used=namco54_.step(); break;
            }
            if(used<=0) used=1;
            mcu_credit_[n] -= static_cast<long long>(used) * MainCyclesPerMcuCycle;
        }
    }
}

void Emulator::scanlineEvent(int scanline) {
    bus_.setScanline(scanline);

    // 64V clocks the Z80 interrupt twice per frame.
    if ((scanline == 64 || scanline == 192) && bus_.mainIrqEnabled())
        z80_.requestIrq(0xff);

    // The two Z8002s receive their non-vectored interrupt at vertical blank.
    if (scanline == 240) {
        namco51_.vblank(true);
        for (int n = 0; n < 2; ++n) {
            if (bus_.subRunning(n) && bus_.subNviEnabled(n))
                z8002_[n].setInputLine(Z8002::NVI_LINE, 1);
        }
        if (bus_.watchdogVblank()) watchdog_reset_pending_ = true;
    }

    if (scanline == 16) namco51_.vblank(false);

}

void Emulator::onCpuTStates(int tstates) {
    if (tstates <= 0) return;

    // Z80 memory/I/O helpers call this observer before the external read/write
    // is performed. Consequently, when a 06XX control write has just happened,
    // its new value is first visible at the beginning of the *next* observer
    // call and machine_cycle_ is already the exact write-completion time.
    const u8 control = bus_.io06Control();
    const u8 oldControl = last_io06_control_;
    if (control != oldControl) {
        last_io06_control_ = control;
        if (control & 0xe0) {
            // The reference device aligns activation to the undivided 48 kHz
            // clock. Its scheduler synchronizes the control write before the
            // timer callback can run. In this single-threaded standalone core
            // the write is already visible at exact M-cycle completion, so one
            // additional base-clock tick reproduces that synchronization gap
            // and prevents an impossible NMI edge between the handler's final
            // control write and RETN. Long-run regression verifies no nested
            // 06XX NMI is accepted inside the ROM's NMI handler.
            const u64 tick = PolePositionTiming::CpuCyclesPerIo06Tick;
            const u64 phase = machine_cycle_ % tick;
            io06_cycles_to_edge_ = (phase ? (tick - phase) : tick) + tick;
            if ((oldControl & 0xe0) == 0) io06_timer_state_ = false;
            io06_read_stretch_ = (control & 0x10) != 0;
        } else {
            io06_cycles_to_edge_ = 0;
            io06_timer_state_ = false;
            io06_read_stretch_ = false;
            bus_.io06ClockEdge(false);
        }
    }

    int remaining = tstates;
    while (remaining > 0) {
        int chunk = remaining;

        // Stop exactly on a 06XX edge so the selected MCU can see the IRQ/RW
        // transition before any cycles after the edge are executed.
        if ((control & 0xe0) && io06_cycles_to_edge_ != 0)
            chunk = std::min<int>(chunk, static_cast<int>(io06_cycles_to_edge_));

        // Likewise, stop on scanline boundaries. This keeps 64V, VBLANK,
        // watchdog and the 51XX TC input cycle-aligned rather than delaying
        // them to the end of an instruction's internal-cycle tail.
        if (next_scanline_cycle_ > machine_cycle_)
            chunk = std::min<int>(chunk, static_cast<int>(next_scanline_cycle_ - machine_cycle_));

        bus_.tick(chunk);
        runSubCpus(chunk);
        runCustomMcus(chunk);
        audio_.tick(chunk);
        machine_cycle_ += static_cast<u64>(chunk);
        remaining -= chunk;

        if ((control & 0xe0) && io06_cycles_to_edge_ != 0) {
            io06_cycles_to_edge_ -= static_cast<u64>(chunk);
            if (io06_cycles_to_edge_ == 0) {
                io06_timer_state_ = !io06_timer_state_;
                bus_.io06ClockEdge(io06_timer_state_);
                if (io06_timer_state_) {
                    if (io06_read_stretch_) io06_read_stretch_ = false;
                    else z80_.requestNmi();
                }
                const unsigned shifts = (control >> 5) & 7;
                io06_cycles_to_edge_ = (PolePositionTiming::CpuCyclesPerIo06Tick / 2ULL) * (1ULL << shifts);
            }
        }

        while (machine_cycle_ >= next_scanline_cycle_) {
            current_scanline_ = (current_scanline_ + 1) % PolePositionTiming::VerticalTotal;
            if (current_scanline_ == 0) ++frame_counter_;
            scanlineEvent(current_scanline_);
            next_scanline_cycle_ += PolePositionTiming::CpuCyclesPerScanline;
        }
    }
}
void Emulator::runFrame() {
    if (!rom_loaded_) return;
    input_.frameTick();

    const u64 target = (frame_counter_ + 1) * PolePositionTiming::CpuCyclesPerFrame;
    while (machine_cycle_ < target) {
        if (z80_.step() <= 0) break;
        if (watchdog_reset_pending_) { ++watchdog_reset_count_; reset(); break; }
    }
    video_.render(bus_.spriteRAM(), bus_.roadRAM(), bus_.alphaRAM(), bus_.viewRAM());
}

void Emulator::runFrames(u64 count) {
    for (u64 i = 0; i < count; ++i) runFrame();
}

} // namespace board_polepositionii
