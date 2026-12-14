// Created by Jacob Hodgkins
#include "Namco54xx.h"

namespace board_polepositionii {

Namco54xx::Namco54xx() : cpu_(MB88xx::Model::MB8844) {
    cpu_.setReadK([this]() -> u8 { return static_cast<u8>((command_ >> 4) & 0x0f); });
    cpu_.setReadR([this](int n) -> u8 { return n == 0 ? static_cast<u8>(command_ & 0x0f) : 0; });
    cpu_.setWriteO([this](u8 data, u8 mask) {
        if (mask == 0x0f) out0_ = static_cast<u8>(data & 0x0f);
        else if (mask == 0xf0) out1_ = static_cast<u8>((data >> 4) & 0x0f);
        ++dac_writes_; if (out0_ || out1_ || out2_) ++nonzero_dac_writes_;
        publish();
    });
    cpu_.setWriteR([this](int n, u8 data) {
        if (n == 1) { out2_ = static_cast<u8>(data & 0x0f); ++dac_writes_; if (out0_ || out1_ || out2_) ++nonzero_dac_writes_; publish(); }
    });
}

void Namco54xx::publish() {
    if (output_) output_(out0_, out1_, out2_);
}

void Namco54xx::resetLine(bool released) {
    cpu_.setResetLine(!released);
    if (!released) {
        command_ = 0;
        out0_ = out1_ = out2_ = 0;
        dac_writes_ = nonzero_dac_writes_ = 0;
        cpu_.setIrqLine(false);
        publish();
    }
}

} // namespace board_polepositionii
