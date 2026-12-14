#pragma once
#include "Types.h"

namespace board_tetris {

// Atari 137412-101 Slapstic, as used by the 8-bit Tetris board.
class Slapstic101 {
public:
    Slapstic101() { reset(); }
    void reset();
    void observe(u16 address);
    int bank() const { return current_bank_; }

private:
    enum State { Idle, Active, AltValid, AltSelect, AltCommit, BitLoad, BitOdd, BitEven };
    static bool inside(u16 a) { return (a & 0xe000) == 0x6000; }
    static bool inMatch(u16 a, u16 mask, u16 value) {
        const u16 m = static_cast<u16>(0xe000 | mask);
        const u16 v = static_cast<u16>(0x6000 | value);
        return (a & m) == v;
    }
    static bool anyMatch(u16 a, u16 mask, u16 value) { return (a & mask) == value; }
    static bool isReset(u16 a) { return a == 0x6000; }

    State state_;
    int current_bank_;
    int loaded_bank_;
};

} // namespace board_tetris
