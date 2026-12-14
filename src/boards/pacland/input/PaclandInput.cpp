#include "PaclandInput.h"
#include <cstring>

namespace board_pacland {

PaclandInput::PaclandInput() { reset(); }

void PaclandInput::reset() {
    std::memset(&state_, 0, sizeof(state_));
    state_.cocktail_cabinet = false;
    // MAME/Namco factory defaults: 3 lives, 1C/1C, demo sounds on,
    // average difficulty, normal trip/round select and freeze off.
    dsw_a_ = 0xff;
    dsw_b_ = 0xff;
}

void PaclandInput::releaseMomentaryInputs() {
    const bool cocktail = state_.cocktail_cabinet;
    std::memset(&state_, 0, sizeof(state_));
    state_.cocktail_cabinet = cocktail;
}

u8 PaclandInput::in0() const {
    u8 v = 0xff;
    if (state_.p2_right) v &= ~0x01;
    if (state_.service1) v &= ~0x02;
    if (state_.coin1) v &= ~0x04;
    if (state_.coin2) v &= ~0x08;
    if (state_.start1) v &= ~0x10;
    if (state_.start2) v &= ~0x20;
    if (state_.service_test) v &= ~0x40;
    if (state_.cocktail_cabinet) v &= ~0x80;
    return v;
}

u8 PaclandInput::in2() const {
    u8 v = 0xff;
    if (state_.p1_up) v &= ~0x08;      // Jump
    if (state_.p1_left) v &= ~0x10;
    if (state_.p1_right) v &= ~0x20;
    if (state_.p2_up) v &= ~0x40;      // Jump (cocktail)
    if (state_.p2_left) v &= ~0x80;
    return v;
}

u8 PaclandInput::multiplexed(unsigned offset) const {
    // Exact nibble wiring used by Pac-Land's CUS60-facing input mux.
    const u8 ports[4] = { dsw_a_, dsw_b_, in0(), in1() };
    const unsigned shift = 4u * (offset & 1u);
    const unsigned port = offset & 2u;
    u8 r = static_cast<u8>((ports[port] << shift) & 0xf0);
    r |= static_cast<u8>((ports[port + 1] >> (4u - shift)) & 0x0f);
    return r;
}

} // namespace board_pacland
