// Created by Jacob Hodgkins
#include "Namco53xx.h"

namespace board_polepositionii {

Namco53xx::Namco53xx() : cpu_(MB88xx::Model::MB8843) {
    cpu_.setReadK([]() -> u8 { return 0; }); // Pole Position hard-wires mode 0.
    cpu_.setReadR([this](int n) -> u8 { return readInput(n); });
    cpu_.setWriteO([this](u8 data, u8) { port_o_ = data; });
    cpu_.setWriteP([](u8) {});
}

u8 Namco53xx::readInput(int n) {
    switch (n & 3) {
    case 0: {
        const u8 steer_new = steering_ ? steering_() : 0;
        steer_accum_ += static_cast<int>(static_cast<s8>(static_cast<u8>(steer_new - steer_last_))) * 2;
        steer_last_ = steer_new;
        if (steer_accum_ < 0) { steer_delta_ = 0; ++steer_accum_; }
        else if (steer_accum_ > 0) { steer_delta_ = 1; --steer_accum_; }
        return static_cast<u8>(steer_accum_ & 1);
    }
    case 1: return static_cast<u8>(steer_delta_ & 1);
    case 2: return static_cast<u8>((dip_ ? dip_() : 0xff) & 0x0f);
    default: return static_cast<u8>(((dip_ ? dip_() : 0xff) >> 4) & 0x0f);
    }
}

void Namco53xx::resetLine(bool released) {
    cpu_.setResetLine(!released);
    if (!released) {
        port_o_ = 0; steer_accum_ = 0; steer_last_ = steering_ ? steering_() : 0; steer_delta_ = 0;
        cpu_.setIrqLine(false);
    }
}

} // namespace board_polepositionii
