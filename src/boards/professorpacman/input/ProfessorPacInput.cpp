#include "ProfessorPacInput.h"
#include <cstring>

namespace board_professorpacman {

ProfessorPacInput::ProfessorPacInput() { reset(); }

void ProfessorPacInput::reset() {
    std::memset(&state_, 0, sizeof(state_));

    // S1 defaults from the Professor Pac-Man operator manual/MAME mapping:
    // bit0 upright=1, bit1 reset-on-powerup No=1, bit2 Halt on error Yes=0,
    // bit3 Beep Yes=0, bit4 32K ROMs=0, remaining switches unused=0.
    dsw_ = 0x03;
}

void ProfessorPacInput::releaseMomentaryInputs() {
    std::memset(&state_, 0, sizeof(state_));
}

u8 ProfessorPacInput::readP1() const {
    // P1HANDLE: active-low coin/service/tilt/start inputs. Bits 6-7 are
    // active-high unused lines and therefore read low.
    u8 v = 0x3f;
    if (state_.coin1)  v &= static_cast<u8>(~0x01u);
    if (state_.coin2)  v &= static_cast<u8>(~0x02u);
    if (state_.service)v &= static_cast<u8>(~0x04u);
    if (state_.tilt)   v &= static_cast<u8>(~0x08u);
    if (state_.start1) v &= static_cast<u8>(~0x10u);
    if (state_.start2) v &= static_cast<u8>(~0x20u);
    return v;
}

u8 ProfessorPacInput::readP2() const {
    // P2HANDLE:
    // bits 0/1/2 = left A/B/C (player 2), bit3 unused high-active;
    // bits 4/5/6 = right A/B/C (player 1), bit7 unused high-active.
    u8 v = 0x77;
    if (state_.p2_a) v &= static_cast<u8>(~0x01u);
    if (state_.p2_b) v &= static_cast<u8>(~0x02u);
    if (state_.p2_c) v &= static_cast<u8>(~0x04u);
    if (state_.p1_a) v &= static_cast<u8>(~0x10u);
    if (state_.p1_b) v &= static_cast<u8>(~0x20u);
    if (state_.p1_c) v &= static_cast<u8>(~0x40u);
    return v;
}

} // namespace board_professorpacman
