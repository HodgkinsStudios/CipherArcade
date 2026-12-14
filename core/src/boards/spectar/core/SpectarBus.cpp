#include "SpectarBus.h"
#include "../input/SpectarInput.h"
#include "../audio/SpectarAudio.h"
#include <algorithm>
#include <cstring>

namespace board_spectar {

SpectarBus::SpectarBus() : sprite1_x_(0),sprite1_y_(0),sprite2_x_(0),sprite2_y_(0),
    sprite_number_(0),sprite_enable_(0),interrupt_condition_(0),cpu_(0),input_(0),audio_(0) {
    ram_.fill(0); video_ram_.fill(0); char_ram_.fill(0); rom_.fill(0xff); sprite_rom_.fill(0xff);
    // Spectar color adapter jumper defaults, matching the original board/MAME init.
    color_latch_[2]=0xda; color_latch_[1]=0xee; color_latch_[0]=0x61;
}

void SpectarBus::connect(M6502* cpu, SpectarInput* input, SpectarAudio* audio) {
    cpu_=cpu; input_=input; audio_=audio;
}

void SpectarBus::resetMachineState() {
    ram_.fill(0); video_ram_.fill(0); char_ram_.fill(0);
    sprite1_x_=sprite1_y_=sprite2_x_=sprite2_y_=0;
    sprite_number_=sprite_enable_=interrupt_condition_=0;
    color_latch_[2]=0xda; color_latch_[1]=0xee; color_latch_[0]=0x61;
}

bool SpectarBus::installProgramRom(u16 address, const u8* data, std::size_t size) {
    if (!data || address >= 0x4000 || static_cast<std::size_t>(address)+size > rom_.size()) return false;
    std::memcpy(&rom_[address], data, size);
    return true;
}

bool SpectarBus::installSpriteRom(const u8* data, std::size_t size) {
    if (!data || size < 0x400) return false;
    std::memcpy(sprite_rom_.data(), data, 0x400);
    return true;
}

u8 SpectarBus::read(u16 a) {
    if (a <= 0x03ff) return ram_[a];
    if (a >= 0x0800 && a <= 0x3fff) return rom_[a];
    if (a >= 0x4000 && a <= 0x47ff) return video_ram_[(a-0x4000)&0x03ff];
    if (a >= 0x4800 && a <= 0x4fff) return char_ram_[a-0x4800];
    if (a >= 0x5100 && a <= 0x51ff) {
        const u8 low = static_cast<u8>(a & 0x03);
        if (low == 0) return input_ ? input_->readDSW() : 0xc9;
        if (low == 1) return input_ ? input_->readIN0() : 0xff;
        if (low == 3) {
            if (cpu_) cpu_->setIRQ(false);
            return interrupt_condition_;
        }
    }
    if (a == 0x5213) return 0xff;
    if (a >= 0xff00) return rom_[0x3f00 + (a-0xff00)];
    return 0xff;
}

void SpectarBus::write(u16 a, u8 v) {
    if (a <= 0x03ff) { ram_[a]=v; return; }
    if (a >= 0x4000 && a <= 0x47ff) { video_ram_[(a-0x4000)&0x03ff]=v; return; }
    if (a >= 0x4800 && a <= 0x4fff) { char_ram_[a-0x4800]=v; return; }
    if (a >= 0x5000 && a <= 0x503f) { sprite1_x_=v; return; }
    if (a >= 0x5040 && a <= 0x507f) { sprite1_y_=v; return; }
    if (a >= 0x5080 && a <= 0x50bf) { sprite2_x_=v; return; }
    if (a >= 0x50c0 && a <= 0x50ff) { sprite2_y_=v; return; }
    if (a >= 0x5100 && a <= 0x51ff) {
        const u8 low = static_cast<u8>(a & 0x03);
        if (low == 0) { sprite_number_=v; return; }
        if (low == 1) { sprite_enable_=v; return; }
    }
    if (a == 0x5200) { if (audio_) audio_->control1(v); return; }
    if (a == 0x5201) { if (audio_) audio_->control2(v); return; }
    if (a >= 0x5210 && a <= 0x5212) { color_latch_[a-0x5210]=v; return; }
}

void SpectarBus::vblankInterrupt() {
    u8 condition = 0x00; // Language = English and VBLANK (active-low bit 7) asserted.
    if (input_) {
        const u8 in0 = input_->readIN0();
        const u8 dsw = input_->readDSW();
        if (!(dsw & 0x01)) condition |= 0x20; // coin 2
        if (!(in0 & 0x80)) condition |= 0x40; // coin 1
    }
    interrupt_condition_ = condition;
    if (cpu_) cpu_->setIRQ(true);
}

} // namespace board_spectar
