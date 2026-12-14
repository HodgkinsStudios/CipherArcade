#pragma once

#include "../core/Types.h"

namespace board_professorpacman {

struct InputState {
    bool p1_a;
    bool p1_b;
    bool p1_c;
    bool p2_a;
    bool p2_b;
    bool p2_c;
    bool coin1;
    bool coin2;
    bool start1;
    bool start2;
    bool service;
    bool tilt;
};

class ProfessorPacInput {
public:
    ProfessorPacInput();

    void reset();
    void releaseMomentaryInputs();

    InputState& state() { return state_; }
    const InputState& state() const { return state_; }

    // Values returned by the Astrocade I/O chip's SI multiplexer.
    u8 readP1() const;
    u8 readP2() const;
    u8 readP3() const { return 0x00; }
    u8 readP4() const { return dsw_; }

    u8 dipSwitch() const { return dsw_; }
    void setDipSwitch(u8 value) { dsw_ = value; }

private:
    InputState state_;
    u8 dsw_;
};

} // namespace board_professorpacman
