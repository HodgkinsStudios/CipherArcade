// Created by Jacob Hodgkins
// Taito SJ main/sound address maps for Elevator Action.
// Created by Jacob Hodgkins
#include "TaitoSJBus.h"

namespace board_elevatoraction {

TaitoSJBus::TaitoSJBus() : input_(0), video_(0), audio_(0), mcu_(0) { reset(); }

void TaitoSJBus::configure(const std::vector<u8>& mainRom,
                           const std::vector<u8>& gfx,
                           ElevatorActionInput* input,
                           TaitoSJVideo* video,
                           TaitoSJAudio* audio,
                           TaitoSJMCU* mcu) {
    mainrom_ = mainRom;
    gfx_ = gfx;
    input_ = input;
    video_ = video;
    audio_ = audio;
    mcu_ = mcu;
    reset();
}

void TaitoSJBus::reset() {
    work_.fill(0);
    char_.fill(0);
    for (auto& v : vram_) v.fill(0);
    misc_.fill(0);
    col_.fill(0);
    sprite_.fill(0);
    palette_.fill(0);
    scroll_.fill(0);
    colorbank_.fill(0);
    gfxptr_[0] = gfxptr_[1] = 0;
    priority_ = video_mode_ = 0;
    bank_ = false;
    coin_locked_ = true;
    watchdog_writes_ = palette_writes_ = char_writes_ = video_mode_writes_ = 0;
    char_generation_ = palette_generation_ = 1;
    vram_generation_.fill(1);
    page_writes_.fill(0);
    d5_writes_.fill(0);
    if (video_) video_->clearCollision();
    if (audio_) audio_->setMasterEnabled(false);
}

void TaitoSJBus::machineSoftReset() {
    // Current Taito SJ machine_reset() performs bankswitch_w(0): bank 0, coin
    // lockout asserted and all board audio gains muted.  Shared RAM, palette,
    // scroll registers and collision latches are not power-cleared by a soft
    // machine reset.
    bank_ = false;
    coin_locked_ = true;
    if (audio_) audio_->setMasterEnabled(false);
}

u8 TaitoSJBus::read8(u16 a) {
    if (a < 0x6000) return a < mainrom_.size() ? mainrom_[a] : 0xff;
    if (a < 0x8000) {
        const u32 offset = (bank_ ? 0x10000u : 0x6000u) + (a - 0x6000u);
        return offset < mainrom_.size() ? mainrom_[offset] : 0xff;
    }
    if (a < 0x8800) return work_[a - 0x8000];
    if (a < 0x9000) return mcu_ ? mcu_->hostRead(a & 1) : 0xff;
    if (a < 0xc000) return char_[a - 0x9000];
    if (a < 0xc400) return misc_[a - 0xc000];
    if (a < 0xc800) return vram_[0][a - 0xc400];
    if (a < 0xcc00) return vram_[1][a - 0xc800];
    if (a < 0xd000) return vram_[2][a - 0xcc00];
    if (a < 0xd100) return col_[a - 0xd000];
    if (a < 0xd200) return sprite_[a - 0xd100];
    if (a < 0xd300) return palette_[a & 0x7f];

    if ((a & 0xff00) == 0xd400) {
        const u8 lo = static_cast<u8>(a & 0x0f);
        if (lo <= 3) return video_ ? video_->collision(lo) : 0;
        if (lo >= 4 && lo <= 7) {
            u16 pointer = static_cast<u16>(gfxptr_[0] | (gfxptr_[1] << 8));
            const u8 result = pointer < gfx_.size() ? gfx_[pointer] : 0;
            ++pointer;
            gfxptr_[0] = static_cast<u8>(pointer);
            gfxptr_[1] = static_cast<u8>(pointer >> 8);
            return result;
        }
        if (lo == 0x8) return input_ ? input_->readIN0() : 0xff;
        if (lo == 0x9) return input_ ? input_->readIN1() : 0xff;
        if (lo == 0xa) return input_ ? input_->dsw1() : 0xff;
        if (lo == 0xb) return input_ ? input_->readIN2() : 0xff;
        if (lo == 0xc) return input_ ? input_->readIN3() : 0xff;
        if (lo == 0xd) return (input_ && audio_) ? input_->readIN4(audio_->inputStatusNibble()) : 0xff;
        if (lo == 0xf) return audio_ ? audio_->mainAyRead() : 0xff;
    }

    if (a >= 0xe000) return a < mainrom_.size() ? mainrom_[a] : 0xff;
    return 0xff;
}

void TaitoSJBus::write8(u16 a, u8 v) {
    ++page_writes_[a >> 8];

    if (a >= 0x8000 && a < 0x8800) { work_[a - 0x8000] = v; return; }
    if (a >= 0x8800 && a < 0x9000) { if (mcu_) mcu_->hostWrite(a & 1, v); return; }
    if (a >= 0x9000 && a < 0xc000) { const std::size_t o=a-0x9000; if(char_[o]!=v){char_[o]=v;++char_generation_;} ++char_writes_; return; }
    if (a >= 0xc000 && a < 0xc400) { misc_[a - 0xc000] = v; return; }
    if (a >= 0xc400 && a < 0xc800) { const std::size_t o=a-0xc400; if(vram_[0][o]!=v){vram_[0][o]=v;++vram_generation_[0];} return; }
    if (a >= 0xc800 && a < 0xcc00) { const std::size_t o=a-0xc800; if(vram_[1][o]!=v){vram_[1][o]=v;++vram_generation_[1];} return; }
    if (a >= 0xcc00 && a < 0xd000) { const std::size_t o=a-0xcc00; if(vram_[2][o]!=v){vram_[2][o]=v;++vram_generation_[2];} return; }
    if (a >= 0xd000 && a < 0xd100) { col_[a - 0xd000] = v; return; }
    if (a >= 0xd100 && a < 0xd200) { sprite_[a - 0xd100] = v; return; }
    if (a >= 0xd200 && a < 0xd300) { const std::size_t o=a&0x7f; if(palette_[o]!=v){palette_[o]=v;++palette_generation_;} ++palette_writes_; return; }
    if (a >= 0xd300 && a < 0xd400) { priority_ = v; return; }

    if ((a & 0xff00) == 0xd400) {
        const u8 lo = static_cast<u8>(a & 0x0f);
        if (lo == 0xe && audio_) audio_->mainAyAddress(v);
        else if (lo == 0xf && audio_) audio_->mainAyData(v);
        return;
    }

    if ((a & 0xff00) == 0xd500) {
        const u8 lo = static_cast<u8>(a & 0x0f);
        ++d5_writes_[lo];
        if (lo <= 5) scroll_[lo] = v;
        else if (lo <= 7) colorbank_[lo - 6] = v;
        else if (lo == 8) { if (video_) video_->clearCollision(); }
        else if (lo == 9 || lo == 0xa) gfxptr_[lo - 9] = v;
        else if (lo == 0xb) { if (audio_) audio_->writeCommand(v); }
        else if (lo == 0xc) { if (audio_) audio_->writeSemaphore2(v); }
        else if (lo == 0xd) ++watchdog_writes_;
        else if (lo == 0xe) {
            bank_ = (v & 0x80) != 0;
            coin_locked_ = (v & 0x01) == 0;
            if (audio_) audio_->setMasterEnabled((v & 0x02) != 0);
        }
        return;
    }

    if ((a & 0xff00) == 0xd600) {
        video_mode_ = v;
        ++video_mode_writes_;
    }
}

TaitoSJSoundBus::TaitoSJSoundBus() : audio_(0) { reset(); }

void TaitoSJSoundBus::configure(const std::vector<u8>& rom, TaitoSJAudio* audio) {
    rom_ = rom;
    audio_ = audio;
    reset();
}

void TaitoSJSoundBus::reset() { ram_.fill(0); }

u8 TaitoSJSoundBus::read8(u16 a) {
    if (a < 0x4000) return a < rom_.size() ? rom_[a] : 0xff;
    if (a >= 0x4000 && a < 0x4400) return ram_[a - 0x4000];
    if (a >= 0x4800 && a < 0x5000) {
        const u8 lo = static_cast<u8>(a & 7);
        if (lo == 1) return audio_ ? audio_->soundAyRead(1) : 0xff;
        if (lo == 3) return audio_ ? audio_->soundAyRead(2) : 0xff;
        if (lo == 5 || lo == 7) return audio_ ? audio_->soundAyRead(3) : 0xff;
    }
    if (a >= 0x5000 && a < 0x5800) {
        if ((a & 3) == 0) return audio_ ? audio_->readCommand() : 0xff;
        if ((a & 3) == 1) return audio_ ? audio_->flags() : 0xff;
    }
    return 0xff;
}

void TaitoSJSoundBus::write8(u16 a, u8 v) {
    if (a >= 0x4000 && a < 0x4400) { ram_[a - 0x4000] = v; return; }
    if (a >= 0x4800 && a < 0x5000) {
        const u8 lo = static_cast<u8>(a & 7);
        if (!audio_) return;
        if (lo == 0) audio_->soundAyAddress(1, v);
        else if (lo == 1) audio_->soundAyData(1, v);
        else if (lo == 2) audio_->soundAyAddress(2, v);
        else if (lo == 3) audio_->soundAyData(2, v);
        else if (lo == 4 || lo == 6) audio_->soundAyAddress(3, v);
        else audio_->soundAyData(3, v);
        return;
    }
    if (a >= 0x5000 && a < 0x5800 && audio_) {
        if ((a & 3) == 0) audio_->clearCommandBit7();
        else if ((a & 3) == 1) audio_->clearSemaphore2();
    }
}

} // namespace board_elevatoraction
