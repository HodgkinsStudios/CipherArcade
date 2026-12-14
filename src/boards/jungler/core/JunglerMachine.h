#pragma once
// Created by Jacob Hodgkins
#include "Z80.h"
#include "../audio/AY8910.h"
#include "../video/JunglerVideo.h"
#include <array>
#include <cstdint>
#include <vector>

struct JunglerInputs {
    // Upright player controls.  Jungler splits these signals across three
    // physical input ports on the original board.
    bool up=false,down=false,left=false,right=false,button=false;
    // Cocktail-side player controls (only used when the Cabinet DIP is set
    // to Cocktail).  These are distinct physical switch inputs.
    bool p2_up=false,p2_down=false,p2_left=false,p2_right=false,p2_button=false;
    bool coin1=false,coin2=false,start1=false,start2=false,service=false;
};

class JunglerMachine {
public:
    static constexpr double MAIN_CLOCK=3072000.0;
    static constexpr std::uint64_t SOUND_BOARD_CLOCK_HZ=14318181ull;
    static constexpr double SOUND_BOARD_CLOCK=double(SOUND_BOARD_CLOCK_HZ);
    static constexpr double SOUND_CLOCK=SOUND_BOARD_CLOCK/8.0;
    static constexpr double PIXEL_CLOCK=6144000.0;
    static constexpr double FRAME_RATE=PIXEL_CLOCK/(384.0*264.0);
    static constexpr int SAMPLE_RATE=48000;

    JunglerMachine();
    bool initialize();
    void reset();
    void setInputs(const JunglerInputs& in){inputs_=in;}
    void setDSW2(std::uint8_t d){dsw2_=d;}
    std::uint8_t dsw2() const{return dsw2_;}
    void runFrame();
    const std::vector<std::uint32_t>& framebuffer() const{return framebuffer_;}
    const std::vector<std::int16_t>& audioBuffer() const{return audio_;}
    void clearAudio(){audio_.clear();}
    std::uint64_t frames() const{return frame_no_;}
    std::uint16_t mainPC() const{return maincpu_.pc();}
    std::uint16_t soundPC() const{return soundcpu_.pc();}
    bool nmiEnabled() const{return latch_[1];}
    bool muted() const{return latch_[2];}
private:
    Jungler_Z80 maincpu_,soundcpu_;
    Jungler_AY8910 ay1_{SOUND_CLOCK},ay2_{SOUND_CLOCK};
    JunglerVideo video_;
    std::array<std::uint8_t,0x8000> mainrom_{};
    std::array<std::uint8_t,0x2000> soundrom_{};
    std::array<std::uint8_t,0x1000> vram_{};
    std::array<std::uint8_t,0x800> workram_{};
    std::array<std::uint8_t,0x400> soundram_{};
    std::array<std::uint8_t,16> radarattr_{};
    std::array<bool,8> latch_{};
    std::array<std::array<int,3>,2> filter_mode_{};
    std::array<std::array<float,3>,2> filter_state_{};
    JunglerInputs inputs_{};
    std::uint8_t dsw2_=0xbf,sound_latch_=0,scrollx_=0,scrolly_=0;
    std::uint64_t frame_no_=0;
    std::uint64_t sound_target_cycles_=0,sound_phase_=0,host_sample_phase_=0;
    int ay_cycle_remainder_=0,resample_count_=0;
    float resample_sum_=0.0f;
    std::array<float,4> filter_alpha_{};
    std::uint64_t watchdog_last_kick_cycle_=0;
    std::vector<std::uint32_t> framebuffer_;
    std::vector<std::int16_t> audio_;

    std::uint8_t mainRead(std::uint16_t a); void mainWrite(std::uint16_t a,std::uint8_t v);
    std::uint8_t soundRead(std::uint16_t a); void soundWrite(std::uint16_t a,std::uint8_t v);
    std::uint8_t p1() const;
    std::uint8_t p2() const;
    std::uint8_t dsw1() const;
    void latchWrite(int bit,bool state);
    void runSoundTo(std::uint64_t target);
    void produceAudio(int sound_cycles);
    float filter(int chip,int ch,float x);
    void filterControl(std::uint16_t addr);
};
