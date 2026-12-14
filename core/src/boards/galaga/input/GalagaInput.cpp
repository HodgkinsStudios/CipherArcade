#include "GalagaInput.h"
namespace board_galaga {
u8 GalagaInput::player1Port() const {
    u8 v = 0xff;
    if (state_.p1_right) v &= ~0x02;
    if (state_.p1_left)  v &= ~0x08;
    if (state_.p1_fire)  v &= ~0x10;
    return v;
}
u8 GalagaInput::player2Port() const {
    u8 v = 0xff;
    if (state_.p2_right) v &= ~0x02;
    if (state_.p2_left)  v &= ~0x08;
    if (state_.p2_fire)  v &= ~0x10;
    return v;
}
u8 GalagaInput::systemPort() const {
    u8 v = 0xff;
    if (state_.start1)       v &= ~0x04;
    if (state_.start2)       v &= ~0x08;
    if (state_.coin1)        v &= ~0x10;
    if (state_.coin2)        v &= ~0x20;
    if (state_.service1)     v &= ~0x40;
    if (state_.service_test) v &= ~0x80;
    return v;
}

u8 GalagaInput::in0Port() const {
    // MAME/original board mapping: P1 directions in the low nibble,
    // cocktail/P2 directions in the high nibble. Galaga is 2-way.
    u8 v = 0xff;
    if (state_.p1_right) v &= ~0x02;
    if (state_.p1_left)  v &= ~0x08;
    if (state_.p2_right) v &= ~0x20;
    if (state_.p2_left)  v &= ~0x80;
    return v;
}
u8 GalagaInput::in1Port() const {
    u8 v = 0xff;
    if (state_.p1_fire)      v &= ~0x01;
    if (state_.p2_fire)      v &= ~0x02;
    if (state_.start1)       v &= ~0x04;
    if (state_.start2)       v &= ~0x08;
    if (state_.coin1)        v &= ~0x10;
    if (state_.coin2)        v &= ~0x20;
    if (state_.service1)     v &= ~0x40;
    if (state_.service_test) v &= ~0x80;
    return v;
}
u8 GalagaInput::dipA() const {
    // Namco factory defaults: Easy difficulty, demo sounds on, freeze/rack test off,
    // unused switches off, upright cabinet.
    return 0xf7;
}
}
