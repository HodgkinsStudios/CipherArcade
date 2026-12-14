// Created by Jacob Hodgkins
#include "AY8910.h"
#include <algorithm>
#include <array>

Jungler_AY8910::Jungler_AY8910(double c):clock_(c){buildLevelTable();reset();}

void Jungler_AY8910::buildLevelTable(){
    // AY-3-8910 resistor model used by modern MAME.  We keep the measured
    // non-linearity but remove the static DC component because this emulator's
    // host PCM path represents the AC audio signal directly.
    static constexpr double r_up=800000.0,r_down=8000000.0,rl=1000.0;
    static constexpr std::array<double,16> r={15950,15350,15090,14760,14275,13620,12890,11370,10600,8590,7190,5985,4820,3945,3017,2345};
    std::array<double,16> temp{};double mn=10.0,mx=0.0;
    for(int j=0;j<16;++j){
        double rt=1.0/r_down+1.0/rl+1.0/r[j];
        double rw=1.0/r[j];
        if(j!=0){rw+=1.0/r_up;rt+=1.0/r_up;}
        temp[j]=rw/rt;mn=std::min(mn,temp[j]);mx=std::max(mx,temp[j]);
    }
    for(int j=0;j<16;++j){const double normalized=(temp[j]-mn)/(mx-mn);level_[j]=float(normalized);}
    level_[0]=0.0f;
}

void Jungler_AY8910::reset(){
    regs_.fill(0);addr_=0;active_=false;tone_.fill({});env_={};noise_count_=0;noise_prescale_=0;rng_=1;
}
void Jungler_AY8910::updateTonePeriod(int ch){tone_[ch].period=std::uint16_t(regs_[ch*2]|((regs_[ch*2+1]&0x0f)<<8));}
void Jungler_AY8910::updateEnvelopePeriod(){env_.period=std::uint16_t(regs_[11]|(std::uint16_t(regs_[12])<<8));}
void Jungler_AY8910::restartEnvelope(){
    const std::uint8_t shape=regs_[13]&0x0f;
    env_.attack=(shape&0x04)?0x0f:0x00;
    if((shape&0x08)==0){env_.hold=1;env_.alternate=env_.attack;}
    else {env_.hold=shape&0x01;env_.alternate=shape&0x02;}
    env_.step=15;env_.holding=0;env_.volume=std::uint8_t(env_.step^env_.attack);
}
void Jungler_AY8910::dataWrite(std::uint8_t v){
    if(!active_)return;
    static constexpr std::uint8_t masks[16]={0xff,0x0f,0xff,0x0f,0xff,0x0f,0x1f,0xff,0x1f,0x1f,0x1f,0xff,0xff,0x0f,0xff,0xff};
    regs_[addr_]=v&masks[addr_];
    if(addr_<=5)updateTonePeriod(addr_/2);else if(addr_==11||addr_==12)updateEnvelopePeriod();else if(addr_==13)restartEnvelope();
}
std::uint8_t Jungler_AY8910::dataRead() const {if(!active_)return 0xff;if(addr_==14&&port_a_read_)return port_a_read_();if(addr_==15&&port_b_read_)return port_b_read_();return regs_[addr_];}
void Jungler_AY8910::noiseTick(){rng_=(rng_>>1)|(((rng_^ (rng_>>3))&1u)<<16);}

std::array<float,3> Jungler_AY8910::tick(){
    // This follows the AY-3-8910 compatibility-mode stream order: tone,
    // prescaled 17-bit noise, mixer gates, then the 16-step envelope.
    for(int ch=0;ch<3;++ch){
        const int period=std::max<int>(1,tone_[ch].period);
        if(++tone_[ch].count>=period){tone_[ch].count-=period;tone_[ch].duty=std::uint8_t((tone_[ch].duty-1)&0x1f);tone_[ch].output=tone_[ch].duty&1;}
    }
    const int np=regs_[6]&0x1f;
    if(++noise_count_>=np){noise_count_=0;noise_prescale_^=1;if(!noise_prescale_)noiseTick();}

    std::array<bool,3> gate{};
    const bool noise=(rng_&1)!=0;
    for(int ch=0;ch<3;++ch)gate[ch]=(tone_[ch].output||((regs_[7]>>ch)&1)) && (noise||((regs_[7]>>(3+ch))&1));

    if(!env_.holding){
        const unsigned threshold=unsigned(env_.period)*2u; // AY envelope divider; period 0 is intentionally faster than period 1.
        if(++env_.count>=int(threshold)){
            env_.count=0;--env_.step;
            if(env_.step<0){
                if(env_.hold){if(env_.alternate)env_.attack^=0x0f;env_.holding=1;env_.step=0;}
                else {if(env_.alternate && (env_.step&16))env_.attack^=0x0f;env_.step&=15;}
            }
        }
    }
    env_.volume=std::uint8_t((env_.step^env_.attack)&15);

    std::array<float,3> out{};
    for(int ch=0;ch<3;++ch){
        const int lev=(regs_[8+ch]&0x10)?env_.volume:(regs_[8+ch]&0x0f);
        const float amp=level_[lev];
        // AC-coupled representation: preserve chip gating and measured volume
        // ratios while avoiding a host-speaker DC bias.
        out[ch]=(lev==0)?0.0f:(gate[ch]?amp:-amp);
    }
    return out;
}
