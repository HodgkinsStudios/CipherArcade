#pragma once
#include "../core/Types.h"

namespace board_tapper {

struct InputState {
    bool p1_up=false, p1_down=false, p1_left=false, p1_right=false, p1_button1=false;
    bool p2_up=false, p2_down=false, p2_left=false, p2_right=false, p2_button1=false;
    bool coin1=false, coin2=false, start1=false, start2=false;
    bool tilt=false, service1=false, service_test=false;
    bool cocktail_cabinet=false;
};

class TapperInput {
public:
    TapperInput();
    void reset();
    void releaseMomentaryInputs();
    InputState& state() { return state_; }
    const InputState& state() const { return state_; }

    u8 readIP0() const;
    u8 readIP1() const;
    u8 readIP2() const;
    u8 readIP3() const;
    u8 readIP4() const { return 0xff; }
    u8 readSoundDIP() const { return sound_dip_; }

    void setDemoSounds(bool enabled);
    void setSoundDIP(u8 v) { sound_dip_=v; }
private:
    InputState state_;
    bool demo_sounds_;
    u8 sound_dip_;
};

} // namespace board_tapper
