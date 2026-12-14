#include "QixInput.h"

namespace board_qix {

u8 QixInput::p1Port() const {
    u8 v = 0xff;
    if (state_.p1_up)      v &= ~0x01;
    if (state_.p1_right)   v &= ~0x02;
    if (state_.p1_down)    v &= ~0x04;
    if (state_.p1_left)    v &= ~0x08;
    if (state_.p1_button2) v &= ~0x10;
    if (state_.p2_start)   v &= ~0x20;
    if (state_.p1_start)   v &= ~0x40;
    if (state_.p1_button1) v &= ~0x80;
    return v;
}

u8 QixInput::p2Port() const {
    u8 v = 0xff;
    if (state_.p2_up)      v &= ~0x01;
    if (state_.p2_right)   v &= ~0x02;
    if (state_.p2_down)    v &= ~0x04;
    if (state_.p2_left)    v &= ~0x08;
    if (state_.p2_button2) v &= ~0x10;
    if (state_.p2_button1) v &= ~0x80;
    return v;
}

u8 QixInput::coinPort() const {
    u8 v = 0xff;
    if (state_.test_advance)   v &= ~0x01;
    if (state_.test_next_line) v &= ~0x02;
    if (state_.test_slew_up)   v &= ~0x04;
    if (state_.test_slew_down) v &= ~0x08;
    if (state_.p1_coin)        v &= ~0x10;
    if (state_.p2_coin)        v &= ~0x20;
    if (state_.coin3)          v &= ~0x40;
    if (state_.tilt)           v &= ~0x80;
    return v;
}

} // namespace board_qix
