#include "Bus.h"
#include "../audio/PacmanAudio.h"
#include "../input/PacmanInput.h"
#include "../video/PacmanVideo.h"
#include "../debug/InspectionHub.h"
#include "../cpu/Z80.h"
#include <algorithm>

namespace board_jrpacman {

Bus::Bus()
    : video_(0), audio_(0), input_(0), inspection_(0), cpu_(0), irq_enable_(false),
      sound_enable_(false), flip_screen_(false), interrupt_vector_(0), scroll_(0),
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
    applyVideoLatches();
}

void Bus::applyVideoLatches() {
    if (!video_) return;
    video_->setFlipScreen(flip_screen_);
    video_->setPaletteBank(video_latch_[0] != 0);
    video_->setColorTableBank(video_latch_[1] != 0);
    video_->setBackgroundPriority(video_latch_[3] != 0);
    video_->setCharBank(video_latch_[4] != 0);
    video_->setSpriteBank(video_latch_[5] != 0);
    video_->setScroll(scroll_);
}

void Bus::resetLatches() {
    irq_enable_ = false;
    sound_enable_ = false;
    flip_screen_ = false;
    interrupt_vector_ = 0;
    output_latch_.fill(0);
    video_latch_.fill(0);
    scroll_ = 0;
    if (cpu_) cpu_->clearIrq();
    if (audio_) audio_->setEnabled(false);
    applyVideoLatches();
}

void Bus::powerOnReset() {
    video_ram_.fill(0);
    color_ram_.fill(0);
    work_ram_.fill(0);
    sprite_ram_.fill(0);
    sprite_coords_.fill(0);
    coin_counter_pulses_ = 0;
    watchdog_writes_ = 0;
    resetLatches();
}

void Bus::reset() { resetLatches(); }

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
    s.video_latch = video_latch_;
    s.scroll = scroll_;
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
    interrupt_vector_ = s.interrupt_vector;
    output_latch_ = s.output_latch;
    video_latch_ = s.video_latch;
    scroll_ = s.scroll;
    coin_counter_pulses_ = s.coin_counter_pulses;
    watchdog_writes_ = s.watchdog_writes;
    if (audio_) audio_->setEnabled(sound_enable_);
    applyVideoLatches();
}

bool Bus::installProgramROM(const std::vector<u8>& rom) {
    if (rom.size() != rom_.size()) return false;
    std::copy(rom.begin(), rom.end(), rom_.begin());
    return true;
}

u8 Bus::peekDecoded(u16 a) const {
    // Jr. Pac-Man program ROM decode.
    if (a <= 0x3FFFu || (a >= 0x8000u && a <= 0xDFFFu)) return rom_[a];

    // One 2 KiB video RAM block.  The split storage is only an internal
    // compatibility convenience for the original emulator's debug APIs.
    if (a >= 0x4000u && a <= 0x43FFu) return video_ram_[a - 0x4000u];
    if (a >= 0x4400u && a <= 0x47FFu) return color_ram_[a - 0x4400u];
    if (a >= 0x4800u && a <= 0x4FEFu) return work_ram_[a - 0x4800u];
    if (a >= 0x4FF0u && a <= 0x4FFFu) return sprite_ram_[a - 0x4FF0u];

    if (input_) {
        if (a >= 0x5000u && a <= 0x503Fu) return input_->readIN0();
        if (a >= 0x5040u && a <= 0x507Fu) return input_->readIN1();
        if (a >= 0x5080u && a <= 0x50BFu) return input_->readDSW1();
    }
    return 0xFF;
}

u8 Bus::peek8(u16 address) const { return peekDecoded(address); }

u8 Bus::read8(u16 a) {
    const u8 value = peekDecoded(a);
    if (inspection_ && inspection_->traceReads()) inspection_->onMemoryRead(a, value);
    return value;
}

void Bus::write8(u16 a, u8 v) {
    if (inspection_ && inspection_->traceWrites()) inspection_->onMemoryWrite(a, v);

    if (a >= 0x4000u && a <= 0x43FFu) {
        video_ram_[a - 0x4000u] = v;
        if (video_) video_->markDirty();
        return;
    }
    if (a >= 0x4400u && a <= 0x47FFu) {
        color_ram_[a - 0x4400u] = v;
        if (video_) video_->markDirty();
        return;
    }
    if (a >= 0x4800u && a <= 0x4FEFu) {
        work_ram_[a - 0x4800u] = v;
        return;
    }
    if (a >= 0x4FF0u && a <= 0x4FFFu) {
        sprite_ram_[a - 0x4FF0u] = v;
        if (video_) video_->markDirty();
        return;
    }

    if (a >= 0x5000u && a <= 0x5007u) {
        const int bit = static_cast<int>(a - 0x5000u);
        const u8 previous = output_latch_[static_cast<std::size_t>(bit)];
        output_latch_[static_cast<std::size_t>(bit)] = static_cast<u8>(v & 1u);
        if (bit == 0) {
            irq_enable_ = output_latch_[0] != 0;
            if (!irq_enable_ && cpu_) cpu_->clearIrq();
        } else if (bit == 1) {
            sound_enable_ = output_latch_[1] != 0;
            if (audio_) audio_->setEnabled(sound_enable_);
        } else if (bit == 3) {
            flip_screen_ = output_latch_[3] != 0;
            if (video_) video_->setFlipScreen(flip_screen_);
        } else if (bit == 7 && previous == 0 && output_latch_[7] != 0) {
            ++coin_counter_pulses_;
        }
        return;
    }

    if (a >= 0x5040u && a <= 0x505Fu) {
        if (audio_) audio_->writeRegister(static_cast<u8>(a - 0x5040u), v);
        return;
    }
    if (a >= 0x5060u && a <= 0x506Fu) {
        sprite_coords_[a - 0x5060u] = v;
        if (video_) video_->markDirty();
        return;
    }
    if (a >= 0x5070u && a <= 0x5077u) {
        const int bit = static_cast<int>(a - 0x5070u);
        video_latch_[static_cast<std::size_t>(bit)] = static_cast<u8>(v & 1u);
        if (video_) {
            switch (bit) {
                case 0: video_->setPaletteBank((v & 1u) != 0); break;
                case 1: video_->setColorTableBank((v & 1u) != 0); break;
                case 3: video_->setBackgroundPriority((v & 1u) != 0); break;
                case 4: video_->setCharBank((v & 1u) != 0); break;
                case 5: video_->setSpriteBank((v & 1u) != 0); break;
                default: break;
            }
        }
        return;
    }
    if (a == 0x5080u) {
        scroll_ = v;
        if (video_) video_->setScroll(v);
        return;
    }
    if (a == 0x50C0u) {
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
    if ((port & 0x00FFu) == 0x00u) interrupt_vector_ = value;
}

} // namespace board_jrpacman
