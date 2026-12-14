#include "Bus.h"
#include "../video/MrDoVideo.h"
#include "../audio/MrDoAudio.h"
#include "../input/MrDoInput.h"
#include "../cpu/Z80.h"
#include <algorithm>

namespace board_mrdo {

Bus::Bus() : video_(0), audio_(0), input_(0), cpu_(0) {
    rom_.fill(0xff);
    powerOnReset();
}

void Bus::connect(MrDoVideo* video, MrDoAudio* audio, MrDoInput* input, Z80* cpu) {
    video_ = video; audio_ = audio; input_ = input; cpu_ = cpu;
}

void Bus::powerOnReset() {
    bg_vram_.fill(0);
    fg_vram_.fill(0);
    sprite_ram_.fill(0);
    work_ram_.fill(0);
    if (video_) video_->reset();
}

void Bus::reset() {
    if (video_) video_->setFlipScreen(false);
    if (cpu_) cpu_->clearIrq();
}

bool Bus::installProgramROM(const std::vector<u8>& rom) {
    if (rom.size() != rom_.size()) return false;
    std::copy(rom.begin(), rom.end(), rom_.begin());
    return true;
}

u8 Bus::peek8(u16 a) const {
    if (a <= 0x7fff) return rom_[a];
    if (a >= 0x8000 && a <= 0x87ff) return bg_vram_[a - 0x8000];
    if (a >= 0x8800 && a <= 0x8fff) return fg_vram_[a - 0x8800];
    if (a == 0x9803) {
        if (!cpu_) return 0xff;
        const u16 hl = cpu_->registers().hl;
        // The canonical Mr. Do! workaround returns ROM[HL].  The supplied
        // program only performs this read with HL in ROM space; do not alias
        // out-of-range values back into the ROM if software does otherwise.
        return hl < 0x8000 ? rom_[hl] : 0xff;
    }
    if (input_) {
        if (a == 0xa000) return input_->readP1();
        if (a == 0xa001) return input_->readP2();
        if (a == 0xa002) return input_->readDSW1();
        if (a == 0xa003) return input_->readDSW2();
    }
    if (a >= 0xe000 && a <= 0xefff) return work_ram_[a - 0xe000];
    return 0xff;
}

u8 Bus::read8(u16 a) { return peek8(a); }

void Bus::write8(u16 a, u8 v) {
    if (a >= 0x8000 && a <= 0x87ff) {
        const std::size_t offset = static_cast<std::size_t>(a - 0x8000);
        if (bg_vram_[offset] != v) {
            bg_vram_[offset] = v;
            if (video_) video_->markBgTileDirty(offset);
        }
        return;
    }
    if (a >= 0x8800 && a <= 0x8fff) {
        const std::size_t offset = static_cast<std::size_t>(a - 0x8800);
        if (fg_vram_[offset] != v) {
            fg_vram_[offset] = v;
            if (video_) video_->markFgTileDirty(offset);
        }
        // Original board also clocks the PAL protection state on these writes;
        // the known original-set read behavior is handled at 0x9803.
        return;
    }
    if (a >= 0x9000 && a <= 0x90ff) {
        sprite_ram_[a - 0x9000] = v;
        return;
    }
    if (a == 0x9800) {
        if (video_) video_->setFlipScreen((v & 1) != 0);
        return;
    }
    if (a == 0x9801) {
        if (audio_) audio_->writeChip1(v);
        return;
    }
    if (a == 0x9802) {
        if (audio_) audio_->writeChip2(v);
        return;
    }
    if (a >= 0xe000 && a <= 0xefff) {
        work_ram_[a - 0xe000] = v;
        return;
    }
    if (a >= 0xf000 && a <= 0xf7ff) {
        if (video_) video_->setScrollX(v);
        return;
    }
    if (a >= 0xf800) {
        if (video_) video_->setScrollY(v);
        return;
    }
}

u8 Bus::ioRead(u16) { return 0xff; }
void Bus::ioWrite(u16, u8) {}

u8 Bus::interruptAcknowledge(u8 requestedVector) {
    // MAME models Mr. Do!'s VBLANK IRQ as HOLD_LINE: it clears after the
    // interrupt acknowledge cycle rather than remaining asserted forever.
    if (cpu_) cpu_->clearIrq();
    return requestedVector;
}

} // namespace board_mrdo
