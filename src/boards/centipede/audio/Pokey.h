// Created by Jacob Hodgkins
#pragma once
#include "../core/Types.h"
#include <array>
namespace board_centipede { class CentipedeAudio;
class Pokey {
public:
    Pokey();
    void reset();
    u8 read(u8 reg);
    void write(u8 reg,u8 data);
    void advanceCycles(int cycles,CentipedeAudio& out);
    u8 audctl()const{return r_[8];}
private:
    int dividerFor(int ch)const;
    s16 filteredSample();
    void clockChannel(int ch,int clocks,u64 startPolyClock);
    std::array<u8,16> r_{};
    std::array<int,4> count_{};
    std::array<bool,4> level_{};
    u64 polyClock_=0;
    u64 sample_phase_=0;
    s32 filter_state_=0;
}; }
