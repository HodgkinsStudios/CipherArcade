#include "Bus.h"
#include "../audio/PacmanAudio.h"
#include "../input/PacmanInput.h"
#include "../video/PacmanVideo.h"
#include "../debug/InspectionHub.h"
#include "../cpu/Z80.h"
#include <algorithm>

namespace pacman_core {

Bus::Bus()
    : video_(0), audio_(0), input_(0), inspection_(0), cpu_(0), video_ram_revision_(0), irq_enable_(false),
      sound_enable_(false), flip_screen_(false), interrupt_vector_(0),
      coin_counter_pulses_(0), watchdog_writes_(0) {
    rom_.fill(0xFF);
    powerOnReset();
}

void Bus::connect(PacmanVideo* video, PacmanAudio* audio, PacmanInput* input,
                  InspectionHub* inspection, Z80* cpu) {
    video_ = video;
    audio_ = audio;
    input_ = input;
    inspection_ = inspection;
    cpu_ = cpu;
}

void Bus::resetLatches() {
    irq_enable_ = false;
    sound_enable_ = false;
    flip_screen_ = false;
    interrupt_vector_ = 0;
    output_latch_.fill(0);
    if (cpu_) cpu_->clearIrq();
    if (audio_) audio_->setEnabled(false);
    if (video_) video_->setFlipScreen(false);
}

void Bus::powerOnReset() {
    // Deterministic test-friendly power-on contents.  A hardware reset itself
    // does not magically zero the board's static RAM, so soft/watchdog reset
    // below intentionally preserves these arrays.
    video_ram_.fill(0);
    ++video_ram_revision_;
    color_ram_.fill(0);
    work_ram_.fill(0);
    sprite_ram_.fill(0);
    sprite_coords_.fill(0);
    coin_counter_pulses_ = 0;
    watchdog_writes_ = 0;
    resetLatches();
}

void Bus::reset() {
    resetLatches();
}

BusStateSnapshot Bus::captureState() const {
    BusStateSnapshot s;
    s.video_ram = video_ram_;
    s.color_ram = color_ram_;
    s.work_ram = work_ram_;
    s.sprite_ram = sprite_ram_;
    s.sprite_coords = sprite_coords_;
    s.irq_enable = irq_enable_;
    s.sound_enable = sound_enable_;
    s.flip_screen = flip_screen_;
    s.interrupt_vector = interrupt_vector_;
    s.output_latch = output_latch_;
    s.coin_counter_pulses = coin_counter_pulses_;
    s.watchdog_writes = watchdog_writes_;
    return s;
}

void Bus::restoreState(const BusStateSnapshot& s) {
    video_ram_ = s.video_ram;
    ++video_ram_revision_;
    color_ram_ = s.color_ram;
    work_ram_ = s.work_ram;
    sprite_ram_ = s.sprite_ram;
    sprite_coords_ = s.sprite_coords;
    irq_enable_ = s.irq_enable;
    sound_enable_ = s.sound_enable;
    flip_screen_ = s.flip_screen;
    interrupt_vector_ = s.interrupt_vector;
    output_latch_ = s.output_latch;
    coin_counter_pulses_ = s.coin_counter_pulses;
    watchdog_writes_ = s.watchdog_writes;
    // Reassert board output levels on attached devices without generating bus
    // activity or coin-counter edges. CPU pending IRQ is restored separately.
    if (audio_) audio_->setEnabled(sound_enable_);
    if (video_) video_->setFlipScreen(flip_screen_);
}

bool Bus::installProgramROM(const std::vector<u8>& rom) {
    if (rom.size() != rom_.size()) return false;
    std::copy(rom.begin(), rom.end(), rom_.begin());
    return true;
}

bool Bus::mirrorMatch(u16 address, u16 start, u16 end, u16 mirror, u16& offset) {
    const u16 canonical = static_cast<u16>(address & static_cast<u16>(~mirror));
    if (canonical < start || canonical > end) return false;
    offset = static_cast<u16>(canonical - start);
    return true;
}

u8 Bus::peekDecoded(u16 a) const {
    // A14 alone distinguishes program ROM from the remainder of the Pac-Man
    // decode after A15's ROM mirror is accounted for. This is the overwhelmingly
    // common opcode/data-fetch path, so keep it to one test + one indexed load.
    if ((a & 0x4000u) == 0) return rom_[a & 0x3FFFu];

    // For board RAM, A15/A13 are mirrors and A12 must be low. The low 12 bits
    // then directly select the physical subregion.
    if ((a & 0x5000u) == 0x4000u) {
        const u16 off12 = static_cast<u16>(a & 0x0FFFu);
        if (off12 < 0x0400u) return video_ram_[off12];
        if (off12 < 0x0800u) return color_ram_[off12 - 0x0400u];
        if (off12 < 0x0C00u) return 0xBF;
        if (off12 >= 0x0FF0u) return sprite_ram_[off12 & 0x000Fu];
        return work_ram_[off12 - 0x0C00u];
    }

    // Low six bits and the board-address mirrors are don't-care lines here.
    // a & 0x50C0 is exactly the canonical value produced by mirror 0xAF3F.
    if (input_) {
        switch (a & 0x50C0u) {
            case 0x5000u: return input_->readIN0();
            case 0x5040u: return input_->readIN1();
            case 0x5080u: return input_->readDSW1();
            case 0x50C0u: return input_->readDSW2();
            default: break;
        }
    }

    return 0xFF;
}

u8 Bus::peek8(u16 address) const { return peekDecoded(address); }

u64 Bus::stateFingerprint4000To4fff() const {
    // This is deliberately byte-for-byte equivalent to calling peek8() for
    // every address from 0x4000 through 0x4FFF and feeding those bytes to
    // FNV-1a. Keep the order aligned with the board decode in peekDecoded().
    u64 hash = 1469598103934665603ULL;
    const auto feed = [&hash](u8 value) {
        hash ^= value;
        hash *= 1099511628211ULL;
    };
    for (u8 value : video_ram_) feed(value);
    for (u8 value : color_ram_) feed(value);
    for (std::size_t i = 0; i < 0x400; ++i) feed(0xBF);
    for (std::size_t i = 0; i < 0x3F0; ++i) feed(work_ram_[i]);
    for (u8 value : sprite_ram_) feed(value);
    return hash;
}

u8 Bus::read8(u16 a) {
    const u8 value = peekDecoded(a);
    // Low-level memory tracing is a research/debug feature. Keep the hot
    // gameplay path completely free of TraceEvent construction/function calls
    // unless the user explicitly enables it.
    if (inspection_ && inspection_->traceReads()) inspection_->onMemoryRead(a, value);
    return value;
}

void Bus::write8(u16 a, u8 v) {
    if (inspection_ && inspection_->traceWrites()) inspection_->onMemoryWrite(a, v);
    if ((a & 0x5000u) == 0x4000u) {
        const u16 off12 = static_cast<u16>(a & 0x0FFFu);
        if (off12 < 0x0400u) {
            if (video_ram_[off12] != v) {
                video_ram_[off12] = v;
                ++video_ram_revision_;
            }
            if (video_) video_->markDirty();
            return;
        }
        if (off12 < 0x0800u) {
            color_ram_[off12 - 0x0400u] = v;
            if (video_) video_->markDirty();
            return;
        }
        if (off12 < 0x0C00u) return; // NOP write
        if (off12 >= 0x0FF0u) {
            sprite_ram_[off12 & 0x000Fu] = v;
            if (video_) video_->markDirty();
            return;
        }
        work_ram_[off12 - 0x0C00u] = v;
        return;
    }

    const u16 latchCanonical = static_cast<u16>(a & 0x50C7u); // mirror 0xAF38
    if (latchCanonical >= 0x5000u && latchCanonical <= 0x5007u) {
        const u16 off = static_cast<u16>(latchCanonical - 0x5000u);
        const int bit = static_cast<int>(off & 7);
        const u8 previous = output_latch_[bit];
        output_latch_[bit] = static_cast<u8>(v & 1);
        if (bit == 0) {
            irq_enable_ = output_latch_[bit] != 0;
            if (!irq_enable_ && cpu_) cpu_->clearIrq();
        } else if (bit == 1) {
            sound_enable_ = output_latch_[bit] != 0;
            if (audio_) audio_->setEnabled(sound_enable_);
        } else if (bit == 3) {
            flip_screen_ = output_latch_[bit] != 0;
            if (video_) video_->setFlipScreen(flip_screen_);
        } else if (bit == 7 && previous == 0 && output_latch_[bit] != 0) {
            ++coin_counter_pulses_;
        }
        return;
    }

    const u16 ioCanonical = static_cast<u16>(a & 0x50FFu); // mirror 0xAF00
    if (ioCanonical >= 0x5040u && ioCanonical <= 0x505Fu) {
        const u16 off = static_cast<u16>(ioCanonical - 0x5040u);
        if (audio_) audio_->writeRegister(static_cast<u8>(off), v);
        return;
    }
    if (ioCanonical >= 0x5060u && ioCanonical <= 0x506Fu) {
        const u16 off = static_cast<u16>(ioCanonical - 0x5060u);
        sprite_coords_[off] = v;
        if (video_) video_->markDirty();
        return;
    }
    if (ioCanonical >= 0x5070u && ioCanonical <= 0x507Fu) return; // NOP write

    const u16 readCanonical = static_cast<u16>(a & 0x50C0u); // mirror 0xAF3F
    if (readCanonical == 0x5080u) return; // NOP write
    if (readCanonical == 0x50C0u) {
        ++watchdog_writes_;
        return;
    }
}

u8 Bus::ioRead(u16 port) {
    const u8 value = 0xFF;
    if (inspection_) inspection_->onIoRead(port, value);
    return value;
}

u8 Bus::interruptAcknowledge(u8 requestedVector) {
    (void)requestedVector;
    if (inspection_) inspection_->onInterruptAcknowledge(interrupt_vector_);
    return interrupt_vector_;
}

void Bus::ioWrite(u16 port, u8 value) {
    if (inspection_) inspection_->onIoWrite(port, value);
    // Pac-Man's sync-bus controller decodes the low I/O address byte. The Z80
    // samples this latch later, during the interrupt acknowledge cycle.
    if ((port & 0x00FF) == 0x00) interrupt_vector_ = value;
}

} // namespace pacman_core
