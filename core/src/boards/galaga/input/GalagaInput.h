#pragma once
#include "../core/Types.h"
namespace board_galaga {
struct InputState {
    bool p1_left=false, p1_right=false, p1_fire=false;
    bool p2_left=false, p2_right=false, p2_fire=false;
    bool coin1=false, coin2=false, start1=false, start2=false;
    bool service1=false, service_test=false;
};
class GalagaInput {
public:
    GalagaInput() { reset(); }
    void reset() { state_ = InputState(); }
    InputState& state() { return state_; }
    const InputState& state() const { return state_; }
    u8 player1Port() const;
    u8 player2Port() const;
    u8 systemPort() const;
    // Physical Galaga input buses consumed by the real Namco 51XX MCU.
    u8 in0Port() const;
    u8 in1Port() const;
    u8 dipA() const;
    u8 dipB() const { return 0x97; } // 1C/1C, 20K/70K/every70K, 3 lives
private:
    InputState state_;
};
}
