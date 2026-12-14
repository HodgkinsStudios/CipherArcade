#include "Bus.h"
#include "../video/M62Video.h"
#include "../audio/IremM62Audio.h"
#include "../input/M62Input.h"
#include "../cpu/Z80.h"
#include <algorithm>

namespace board_kungfumaster {

Bus::Bus() : video_(0), audio_(0), input_(0), cpu_(0), hscroll_(0) {
    rom_.fill(0xff);
    powerOnReset();
}

void Bus::connect(M62Video* video, IremM62Audio* audio, M62Input* input, Z80* cpu) {
    video_ = video;
    audio_ = audio;
    input_ = input;
    cpu_ = cpu;
}

bool Bus::installProgramROM(const std::vector<u8>& rom) {
    if (rom.size() != rom_.size()) return false;
    std::copy(rom.begin(), rom.end(), rom_.begin());
    return true;
}

void Bus::powerOnReset() {
    sprite_ram_.fill(0);
    tile_ram_.fill(0);
    work_ram_.fill(0);
    reset();
}

void Bus::reset() {
    hscroll_ = 0;
    if (cpu_) cpu_->clearIrq();
    if (video_) video_->setFlipScreen(false);
}

u8 Bus::read8(u16 address) {
    if (address < 0x8000) return rom_[address];
    if (address >= 0xd000 && address <= 0xdfff) return tile_ram_[address - 0xd000];
    if (address >= 0xe000 && address <= 0xefff) return work_ram_[address - 0xe000];
    return 0xff;
}

void Bus::write8(u16 address, u8 value) {
    if (address == 0xa000) {
        hscroll_ = static_cast<u16>((hscroll_ & 0xff00) | value);
        if (video_) video_->markDirty();
        return;
    }
    if (address == 0xb000) {
        hscroll_ = static_cast<u16>((hscroll_ & 0x00ff) | (u16(value) << 8));
        if (video_) video_->markDirty();
        return;
    }
    if (address >= 0xc000 && address <= 0xc0ff) {
        sprite_ram_[address - 0xc000] = value;
        if (video_) video_->markDirty();
        return;
    }
    if (address >= 0xd000 && address <= 0xdfff) {
        tile_ram_[address - 0xd000] = value;
        if (video_) video_->markDirty();
        return;
    }
    if (address >= 0xe000 && address <= 0xefff) {
        work_ram_[address - 0xe000] = value;
    }
}

u8 Bus::ioRead(u16 port) {
    if (!input_) return 0xff;
    switch (port & 0xff) {
        case 0x00: return input_->readSystem();
        case 0x01: return input_->readP1();
        case 0x02: return input_->readP2();
        case 0x03: return input_->readDSW1();
        case 0x04: return input_->readDSW2();
        default: return 0xff;
    }
}

void Bus::ioWrite(u16 port, u8 value) {
    switch (port & 0xff) {
        case 0x00:
            if (audio_) audio_->commandWrite(value);
            break;
        case 0x01:
            if (video_) {
                const u8 dsw2 = input_ ? input_->readDSW2() : 0xff;
                const u8 effective = static_cast<u8>(value ^ ((~dsw2) & 0x01));
                video_->setFlipScreen((effective & 0x01) != 0);
            }
            // Bits 1/2 are physical coin counters and don't affect gameplay.
            break;
        default:
            break;
    }
}

u8 Bus::interruptAcknowledge(u8) {
    if (cpu_) cpu_->clearIrq();
    return 0xff;
}

} // namespace board_kungfumaster
