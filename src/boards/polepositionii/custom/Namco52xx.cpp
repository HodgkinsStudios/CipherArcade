// Created by Jacob Hodgkins
#include "Namco52xx.h"

namespace board_polepositionii {

Namco52xx::Namco52xx() : cpu_(MB88xx::Model::MB8843) {
    cpu_.setReadK([this]() -> u8 { return static_cast<u8>(command_ & 0x0f); });
    cpu_.setReadSI([]() -> bool { return true; }); // Pole Position ties SI to +5V.
    cpu_.setReadR([this](int n) -> u8 {
        const u8 value = sampleByte();
        if ((n & 3) == 0) return static_cast<u8>(value & 0x0f);
        if ((n & 3) == 1) return static_cast<u8>((value >> 4) & 0x0f);
        return 0;
    });
    cpu_.setWriteR([this](int n, u8 data) {
        if ((n & 3) == 2) address_ = static_cast<u16>((address_ & 0xfff0) | u16(data & 0x0f));
        else if ((n & 3) == 3) address_ = static_cast<u16>((address_ & 0xff0f) | (u16(data & 0x0f) << 4));
    });
    cpu_.setWriteO([this](u8 data, u8) { address_ = static_cast<u16>((address_ & 0x00ff) | (u16(data) << 8)); });
    cpu_.setWriteP([this](u8 data) { dac_output_ = static_cast<u8>(data & 0x0f); ++dac_writes_; publish(); });
    cpu_.setTcLine(false); // Pole Position grounds TC; no external 555 playback clock.
}

u8 Namco52xx::sampleByte() const {
    if (!sample_rom_ || address_ >= sample_rom_->size()) return 0xff;
    return (*sample_rom_)[address_];
}

void Namco52xx::publish() { if (output_) output_(dac_output_); }

void Namco52xx::resetLine(bool released) {
    cpu_.setResetLine(!released);
    if (!released) {
        command_ = 0; address_ = 0; dac_output_ = 0; dac_writes_ = 0;
        cpu_.setIrqLine(false); cpu_.setTcLine(false); publish();
    }
}

} // namespace board_polepositionii
