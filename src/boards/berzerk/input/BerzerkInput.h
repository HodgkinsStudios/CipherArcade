#pragma once
#include "../core/Types.h"

namespace board_berzerk {

struct InputState {
    bool p1_up, p1_down, p1_left, p1_right, p1_fire;
    bool p2_up, p2_down, p2_left, p2_right, p2_fire;
    bool coin1, coin2, coin3, start1, start2;
    bool service1, service2;
    bool cocktail_cabinet;
};

class BerzerkInput {
public:
    BerzerkInput();
    void reset();
    void releaseMomentaryInputs();
    InputState& state() { return state_; }
    const InputState& state() const { return state_; }

    u8 readP1() const;
    u8 readP2() const;
    u8 readSystem() const;
    u8 readF2() const { return f2_; }
    u8 readF3() const { return f3_; }
    u8 readF4() const { return f4_; }
    u8 readF5() const { return f5_; }
    u8 readF6() const { return f6_; }
    u8 readSW2() const;

    void setF2(u8 v) { f2_ = v; }
    void setF3(u8 v) { f3_ = v; }
    void setF4(u8 v) { f4_ = v; }
    void setF5(u8 v) { f5_ = v; }
    void setF6(u8 v) { f6_ = v; }

private:
    InputState state_;
    u8 f2_, f3_, f4_, f5_, f6_;
};

} // namespace board_berzerk
