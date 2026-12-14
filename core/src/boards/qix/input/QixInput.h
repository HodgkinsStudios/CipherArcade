#pragma once
#include "../core/Types.h"

namespace board_qix {

struct QixInputState {
    bool p1_up=false, p1_down=false, p1_left=false, p1_right=false;
    bool p1_button1=false, p1_button2=false, p1_coin=false, p1_start=false;
    bool p2_up=false, p2_down=false, p2_left=false, p2_right=false;
    bool p2_button1=false, p2_button2=false, p2_coin=false, p2_start=false;
    // Qix has three physical coin inputs plus tilt.  P1/P2 coin preserve the
    // inherited frontend naming for coin slots 1/2; coin3/tilt are cabinet
    // inputs exposed on fixed maintenance keys.
    bool coin3=false, tilt=false;

    // Qix coin-door/operator switches (all active low on PIA 0 port B).
    bool test_advance=false;
    bool test_next_line=false;
    bool test_slew_up=false;
    bool test_slew_down=false;
};

class QixInput {
public:
    void reset() { state_ = QixInputState(); }
    QixInputState& state() { return state_; }
    const QixInputState& state() const { return state_; }

    u8 p1Port() const;
    u8 p2Port() const;
    u8 coinPort() const;

private:
    QixInputState state_;
};

} // namespace board_qix
