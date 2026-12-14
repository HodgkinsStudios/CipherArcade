// Created by Jacob Hodgkins
#include "JunglerMachine.h"
#include "../generated/EmbeddedJunglerROM.h"
#include <algorithm>
#include <cmath>
#include <cstring>

using jungler_embedded::find;
JunglerMachine::JunglerMachine(){
    filter_alpha_[0]=1.0f;
    constexpr double req=(1000.0*5100.0)/(1000.0+5100.0);
    constexpr double ay_rate=SOUND_CLOCK/8.0;
    for(int m=1;m<4;++m){const double cap=((m&1)?220e-9:0.0)+((m&2)?47e-9:0.0);filter_alpha_[m]=float(1.0-std::exp(-1.0/(req*cap*ay_rate)));}
    maincpu_.connect([this](auto a){return mainRead(a);},[this](auto a,auto v){mainWrite(a,v);},[](auto){return std::uint8_t(0xff);},[](auto,auto){});
    soundcpu_.connect([this](auto a){return soundRead(a);},[this](auto a,auto v){soundWrite(a,v);},[](auto){return std::uint8_t(0xff);},[](auto,auto){});
    ay1_.setPortARead([this](){return sound_latch_;});
    ay1_.setPortBRead([this](){static constexpr std::uint8_t t[10]={0x00,0x10,0x20,0x30,0x40,0x90,0xa0,0xb0,0xa0,0xd0};return t[(soundcpu_.cycles()/512)%10];});
}
bool JunglerMachine::initialize(){
    const char* mnames[4]={"jungr1","jungr2","jungr3","jungr4"};mainrom_.fill(0xff);for(int i=0;i<4;++i){auto*r=find(mnames[i]);if(!r||r->size!=0x1000)return false;std::memcpy(mainrom_.data()+i*0x1000,r->data,0x1000);}soundrom_.fill(0xff);auto*sr=find("1b");if(!sr)return false;std::memcpy(soundrom_.data(),sr->data,sr->size);
    std::array<std::uint8_t,0x1000> gfx{};auto*g0=find("5k"),*g1=find("5m"),*dots=find("82s129.10g"),*pal=find("18s030.8b"),*lut=find("tbp24s10.9d");if(!g0||!g1||!dots||!pal||!lut)return false;std::memcpy(gfx.data(),g0->data,g0->size);std::memcpy(gfx.data()+0x800,g1->data,g1->size);video_.load(gfx.data(),gfx.size(),dots->data,dots->size,pal->data,pal->size,lut->data,lut->size);reset();return true;
}
void JunglerMachine::reset(){maincpu_.reset();soundcpu_.reset();ay1_.reset();ay2_.reset();vram_.fill(0);workram_.fill(0);soundram_.fill(0);radarattr_.fill(0);latch_.fill(false);for(auto&a:filter_mode_)a.fill(0);for(auto&a:filter_state_)a.fill(0);sound_latch_=scrollx_=scrolly_=0;frame_no_=0;sound_target_cycles_=0;sound_phase_=0;host_sample_phase_=0;ay_cycle_remainder_=0;resample_count_=0;resample_sum_=0.0f;watchdog_last_kick_cycle_=0;audio_.clear();audio_.reserve(1024);framebuffer_.assign(std::size_t(JunglerVideo::WIDTH)*JunglerVideo::HEIGHT,0xff000000u);}
std::uint8_t JunglerMachine::p1() const{
    std::uint8_t v=0xff;
    // MAME/Jungler P1 port: cocktail UP, service, upright fire/left/right, coins.
    if(inputs_.p2_up)v&=~0x01;
    if(inputs_.service)v&=~0x04;
    if(inputs_.button)v&=~0x08;
    if(inputs_.left)v&=~0x10;
    if(inputs_.right)v&=~0x20;
    if(inputs_.coin2)v&=~0x40;
    if(inputs_.coin1)v&=~0x80;
    return v;
}
std::uint8_t JunglerMachine::p2() const{
    std::uint8_t v=0xff;
    // MAME/Jungler P2 port: upright UP plus the remaining cocktail controls
    // and both start switches.  The port name is a PCB label, not a player ID.
    if(inputs_.up)v&=~0x01;
    if(inputs_.p2_down)v&=~0x02;
    if(inputs_.p2_button)v&=~0x08;
    if(inputs_.p2_right)v&=~0x10;
    if(inputs_.p2_left)v&=~0x20;
    if(inputs_.start2)v&=~0x40;
    if(inputs_.start1)v&=~0x80;
    return v;
}
std::uint8_t JunglerMachine::dsw1() const{std::uint8_t v=0xff;if(inputs_.down)v&=~0x80;return v;}
std::uint8_t JunglerMachine::mainRead(std::uint16_t a){if(a<0x8000)return mainrom_[a];if(a>=0x8000&&a<=0x8fff)return vram_[a-0x8000];if(a>=0x9800&&a<=0x9fff)return workram_[a-0x9800];if(a==0xa000)return p1();if(a==0xa080)return p2();if(a==0xa100)return dsw1();if(a==0xa180)return dsw2_;return 0xff;}
void JunglerMachine::latchWrite(int bit,bool s){bool old=latch_[bit];latch_[bit]=s;if(bit==0&&!old&&s)soundcpu_.pulseIRQ();}
void JunglerMachine::mainWrite(std::uint16_t a,std::uint8_t v){if(a>=0x8000&&a<=0x8fff){vram_[a-0x8000]=v;return;}if(a>=0x9800&&a<=0x9fff){workram_[a-0x9800]=v;return;}if(a>=0xa000&&a<=0xa0ff){
        // Radar attribute RAM is mirrored through A0FF; A080 overlaps the
        // watchdog strobe on the real decode and therefore performs both.
        radarattr_[a&15]=v;if(a==0xa080)watchdog_last_kick_cycle_=maincpu_.cycles();return;}if(a==0xa100){sound_latch_=v;return;}if(a==0xa130){scrollx_=v;return;}if(a==0xa140){scrolly_=v;return;}if(a>=0xa180&&a<=0xa187){latchWrite(a&7,(v&1)!=0);return;}}
std::uint8_t JunglerMachine::soundRead(std::uint16_t a){if(a<0x2000)return soundrom_[a];if(a>=0x2000&&a<=0x2fff)return soundram_[a&0x3ff];if(a>=0x4000&&a<=0x4fff)return ay1_.dataRead();if(a>=0x6000&&a<=0x6fff)return ay2_.dataRead();return 0xff;}
void JunglerMachine::filterControl(std::uint16_t a){unsigned o=a-0x3000;filter_mode_[1][0]=(o>>0)&3;filter_mode_[1][1]=(o>>2)&3;filter_mode_[1][2]=(o>>4)&3;filter_mode_[0][0]=(o>>6)&3;filter_mode_[0][1]=(o>>8)&3;filter_mode_[0][2]=(o>>10)&3;}
void JunglerMachine::soundWrite(std::uint16_t a,std::uint8_t v){if(a>=0x2000&&a<=0x2fff){soundram_[a&0x3ff]=v;return;}if(a>=0x3000&&a<=0x3fff){filterControl(a);return;}if(a>=0x4000&&a<=0x4fff){ay1_.dataWrite(v);return;}if(a>=0x5000&&a<=0x5fff){ay1_.address(v);return;}if(a>=0x6000&&a<=0x6fff){ay2_.dataWrite(v);return;}if(a>=0x7000&&a<=0x7fff){ay2_.address(v);return;}}
float JunglerMachine::filter(int chip,int ch,float x){const int m=filter_mode_[chip][ch]&3;float& st=filter_state_[chip][ch];st+=filter_alpha_[m]*(x-st);return st;}
void JunglerMachine::produceAudio(int cyc){
    ay_cycle_remainder_+=cyc;
    while(ay_cycle_remainder_>=8){
        ay_cycle_remainder_-=8;
        const auto a=ay1_.tick(),b=ay2_.tick();
        float s=0.0f;for(int c=0;c<3;++c)s+=0.60f*filter(0,c,a[c])+0.60f*filter(1,c,b[c]);
        if(latch_[2])s=0.0f;
        s*=0.22f;
        resample_sum_+=s;++resample_count_;
        // AY stream rate is exactly SOUND_BOARD_CLOCK_HZ/64.  Keep the
        // 48-kHz resampler on an integer rational phase accumulator so long
        // runs cannot drift due to floating-point accumulation.
        host_sample_phase_+=std::uint64_t(SAMPLE_RATE)*64ull;
        if(host_sample_phase_>=SOUND_BOARD_CLOCK_HZ){
            host_sample_phase_-=SOUND_BOARD_CLOCK_HZ;
            const float avg=resample_count_?resample_sum_/float(resample_count_):0.0f;
            const int q=int(std::lround(avg*32767.0f));audio_.push_back(std::int16_t(std::clamp(q,-32768,32767)));
            resample_sum_=0.0f;resample_count_=0;
        }
    }
}
void JunglerMachine::runSoundTo(std::uint64_t target){while(soundcpu_.cycles()<target){int c=soundcpu_.step();produceAudio(c);}}
void JunglerMachine::runFrame(){
    const std::uint64_t base=frame_no_*50688ull;
    // One raster line is exactly 1/16000 second.  The sound CPU runs at
    // 14,318,181/8 Hz, therefore its exact line increment is the rational
    // 14,318,181 / 128,000 cycles.
    constexpr std::uint64_t sound_line_num=SOUND_BOARD_CLOCK_HZ;
    constexpr std::uint64_t sound_line_den=128000ull;
    constexpr std::uint64_t watchdog_cycles=std::uint64_t(MAIN_CLOCK*3.0);
    for(int line=0;line<264;++line){
        if(line==240&&latch_[1])maincpu_.pulseNMI();
        const std::uint64_t mt=base+std::uint64_t(line+1)*192ull;
        while(maincpu_.cycles()<mt)maincpu_.step();
        sound_phase_+=sound_line_num;
        sound_target_cycles_+=sound_phase_/sound_line_den;
        sound_phase_%=sound_line_den;
        runSoundTo(sound_target_cycles_);
        // Generic MAME WATCHDOG_TIMER default: 3 seconds.  Scanline-level
        // checking keeps expiry within ~62.5 us of the reference timer.
        if(maincpu_.cycles()-watchdog_last_kick_cycle_>=watchdog_cycles){reset();return;}
    }
    video_.render(vram_.data(),radarattr_.data(),scrollx_,scrolly_,latch_[3],latch_[7],framebuffer_);
    ++frame_no_;
}
