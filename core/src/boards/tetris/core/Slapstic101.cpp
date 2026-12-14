#include "Slapstic101.h"

namespace board_tetris {

void Slapstic101::reset() {
    state_ = Idle;
    current_bank_ = 3;
    loaded_bank_ = 3;
}

void Slapstic101::observe(u16 a) {
    switch (state_) {
        case Idle:
            if (isReset(a)) state_ = Active;
            return;

        case Active:
            if (a == 0x6080) { current_bank_ = 0; state_ = Idle; }
            else if (a == 0x6090) { current_bank_ = 1; state_ = Idle; }
            else if (a == 0x60a0) { current_bank_ = 2; state_ = Idle; }
            else if (a == 0x60b0) { current_bank_ = 3; state_ = Idle; }
            else if (inMatch(a, 0x1f00, 0x1e00)) state_ = AltValid;
            else if (inMatch(a, 0x1ff0, 0x1540)) state_ = BitLoad;
            return;

        case AltValid:
            if (isReset(a)) state_ = Active;
            else if (!inside(a) && anyMatch(a, 0x1fff, 0x1fff)) state_ = AltSelect;
            else state_ = Active;
            return;

        case AltSelect:
            if (isReset(a)) state_ = Active;
            else if (inMatch(a, 0x1ffc, 0x1b5c)) {
                loaded_bank_ = a & 3;
                state_ = AltCommit;
            } else state_ = Active;
            return;

        case AltCommit:
            if (isReset(a)) state_ = Active;
            else if (inMatch(a, 0x1fcf, 0x0080)) {
                current_bank_ = loaded_bank_ & 3;
                state_ = Idle;
            }
            return;

        case BitLoad:
            if (isReset(a)) state_ = Active;
            else if (inMatch(a, 0x1fcf, 0x0080)) {
                loaded_bank_ = current_bank_;
                state_ = BitOdd;
            }
            return;

        case BitOdd:
        case BitEven: {
            if (isReset(a)) { state_ = Active; return; }
            if (inMatch(a, 0x1ff8, 0x1550)) {
                current_bank_ = loaded_bank_ & 3;
                state_ = Idle;
                return;
            }
            const bool odd = state_ == BitOdd;
            bool changed = true;
            if (odd) {
                if      (inMatch(a,0x1ff3,0x1540)) loaded_bank_ &= ~1;
                else if (inMatch(a,0x1ff3,0x1541)) loaded_bank_ |=  1;
                else if (inMatch(a,0x1ff3,0x1542)) loaded_bank_ &= ~2;
                else if (inMatch(a,0x1ff3,0x1543)) loaded_bank_ |=  2;
                else changed = false;
            } else {
                if      (inMatch(a,0x1ff3,0x1543)) loaded_bank_ &= ~1;
                else if (inMatch(a,0x1ff3,0x1542)) loaded_bank_ |=  1;
                else if (inMatch(a,0x1ff3,0x1541)) loaded_bank_ &= ~2;
                else if (inMatch(a,0x1ff3,0x1540)) loaded_bank_ |=  2;
                else changed = false;
            }
            if (changed) state_ = odd ? BitEven : BitOdd;
            return;
        }
    }
}

} // namespace board_tetris
