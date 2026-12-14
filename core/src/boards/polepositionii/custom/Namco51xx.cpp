// Created by Jacob Hodgkins
#include "Namco51xx.h"

namespace board_polepositionii {

Namco51xx::Namco51xx() : cpu_(MB88xx::Model::MB8843) {
    cpu_.setReadK([this]() -> u8 { return static_cast<u8>((rw_ << 3) | (port_o_ & 0x07)); });
    cpu_.setReadR([this](int n) -> u8 { return input_ ? static_cast<u8>(input_(n) & 0x0f) : 0x0f; });
    cpu_.setWriteO([this](u8 data, u8) { port_o_ = data; });
    cpu_.setWriteP([this](u8 data) { port_p_ = static_cast<u8>(data & 0x0f); if (output_) output_(port_p_); });
    cpu_.setTcLine(true);
}

void Namco51xx::resetLine(bool released) {
    cpu_.setResetLine(!released);
    if (!released) {
        port_o_ = 0;
        port_p_ = 0;
        rw_ = 0;
        cpu_.setIrqLine(false);
        cpu_.setTcLine(true);
    }
}

void Namco51xx::vblank(bool state) {
    // Namco wrapper: vblank high drives the MCU TC logical input low.
    cpu_.setTcLine(!state);
}

} // namespace board_polepositionii
