#include "Bus.h"
#include "../audio/PacmanAudio.h"
#include "../input/PacmanInput.h"
#include "../video/PacmanVideo.h"
#include "../debug/InspectionHub.h"
#include "../cpu/Z80.h"
#include <algorithm>

namespace board_mspacman {

Bus::Bus()
    : video_(0), audio_(0), input_(0), inspection_(0), cpu_(0), irq_enable_(false),
      sound_enable_(false), flip_screen_(false), ms_decode_enabled_(true), interrupt_vector_(0),
      coin_counter_pulses_(0), watchdog_writes_(0) {
    normal_rom_.fill(0xFF);
    decoded_rom_.fill(0xFF);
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
    video_ram_.fill(0);
    color_ram_.fill(0);
    work_ram_.fill(0);
    sprite_ram_.fill(0);
    sprite_coords_.fill(0);
    coin_counter_pulses_ = 0;
    watchdog_writes_ = 0;
    // MAME initializes the production daughterboard with overlay decode active.
    // Subsequent trap accesses control the latch. A Z80-only reset does not
    // rewrite this daughterboard state.
    ms_decode_enabled_ = true;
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
    s.ms_decode_enabled = ms_decode_enabled_;
    s.interrupt_vector = interrupt_vector_;
    s.output_latch = output_latch_;
    s.coin_counter_pulses = coin_counter_pulses_;
    s.watchdog_writes = watchdog_writes_;
    return s;
}

void Bus::restoreState(const BusStateSnapshot& s) {
    video_ram_ = s.video_ram;
    color_ram_ = s.color_ram;
    work_ram_ = s.work_ram;
    sprite_ram_ = s.sprite_ram;
    sprite_coords_ = s.sprite_coords;
    irq_enable_ = s.irq_enable;
    sound_enable_ = s.sound_enable;
    flip_screen_ = s.flip_screen;
    ms_decode_enabled_ = s.ms_decode_enabled;
    interrupt_vector_ = s.interrupt_vector;
    output_latch_ = s.output_latch;
    coin_counter_pulses_ = s.coin_counter_pulses;
    watchdog_writes_ = s.watchdog_writes;
    if (audio_) audio_->setEnabled(sound_enable_);
    if (video_) video_->setFlipScreen(flip_screen_);
}

bool Bus::installProgramROM(const std::vector<u8>& rom) {
    if (rom.size() != 0x20000) return false;
    std::copy(rom.begin(), rom.begin() + 0x10000, normal_rom_.begin());
    std::copy(rom.begin() + 0x10000, rom.end(), decoded_rom_.begin());
    ms_decode_enabled_ = true;
    return true;
}

bool Bus::isProgramROMAddress(u16 a) const {
    return a < 0x4000u || (a >= 0x8000u && a < 0xC000u);
}

bool Bus::isMsDecodeEnableTrap(u16 a) {
    return a >= 0x3FF8u && a <= 0x3FFFu;
}

bool Bus::isMsDecodeDisableTrap(u16 a) {
    return (a >= 0x0038u && a <= 0x003Fu) ||
           (a >= 0x03B0u && a <= 0x03B7u) ||
           (a >= 0x1600u && a <= 0x1607u) ||
           (a >= 0x2120u && a <= 0x2127u) ||
           (a >= 0x3FF0u && a <= 0x3FF7u) ||
           (a >= 0x8000u && a <= 0x8007u) ||
           (a >= 0x97F0u && a <= 0x97F7u);
}

u8 Bus::peekDecoded(u16 a) const {
    if (isProgramROMAddress(a)) return ms_decode_enabled_ ? decoded_rom_[a] : normal_rom_[a];

    if ((a & 0x5000u) == 0x4000u) {
        const u16 off12 = static_cast<u16>(a & 0x0FFFu);
        if (off12 < 0x0400u) return video_ram_[off12];
        if (off12 < 0x0800u) return color_ram_[off12 - 0x0400u];
        if (off12 < 0x0C00u) return 0xBF;
        if (off12 >= 0x0FF0u) return sprite_ram_[off12 & 0x000Fu];
        return work_ram_[off12 - 0x0C00u];
    }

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

u8 Bus::read8(u16 a) {
    u8 value;
    // Trap reads return from the bank selected by that very access, matching
    // the daughterboard PAL behavior documented by MAME.
    if (isMsDecodeEnableTrap(a)) {
        ms_decode_enabled_ = true;
        value = decoded_rom_[a];
    } else if (isMsDecodeDisableTrap(a)) {
        ms_decode_enabled_ = false;
        value = normal_rom_[a];
    } else {
        value = peekDecoded(a);
    }

    if (inspection_ && inspection_->traceReads()) inspection_->onMemoryRead(a, value);
    return value;
}

void Bus::write8(u16 a, u8 v) {
    if (inspection_ && inspection_->traceWrites()) inspection_->onMemoryWrite(a, v);

    // Any memory access to a trap affects the overlay latch, including writes.
    if (isMsDecodeEnableTrap(a)) { ms_decode_enabled_ = true; return; }
    if (isMsDecodeDisableTrap(a)) { ms_decode_enabled_ = false; return; }

    if (isProgramROMAddress(a)) return;

    if ((a & 0x5000u) == 0x4000u) {
        const u16 off12 = static_cast<u16>(a & 0x0FFFu);
        if (off12 < 0x0400u) {
            video_ram_[off12] = v;
            if (video_) video_->markDirty();
            return;
        }
        if (off12 < 0x0800u) {
            color_ram_[off12 - 0x0400u] = v;
            if (video_) video_->markDirty();
            return;
        }
        if (off12 < 0x0C00u) return;
        if (off12 >= 0x0FF0u) {
            sprite_ram_[off12 & 0x000Fu] = v;
            if (video_) video_->markDirty();
            return;
        }
        work_ram_[off12 - 0x0C00u] = v;
        return;
    }

    const u16 latchCanonical = static_cast<u16>(a & 0x50C7u);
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

    const u16 ioCanonical = static_cast<u16>(a & 0x50FFu);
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
    if (ioCanonical >= 0x5070u && ioCanonical <= 0x507Fu) return;

    const u16 readCanonical = static_cast<u16>(a & 0x50C0u);
    if (readCanonical == 0x5080u) return;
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
    if ((port & 0x00FF) == 0x00) interrupt_vector_ = value;
}

} // namespace board_mspacman
