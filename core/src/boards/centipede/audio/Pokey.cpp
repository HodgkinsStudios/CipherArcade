// Created by Jacob Hodgkins
#include "Pokey.h"
#include "CentipedeAudio.h"
#include "../core/Timing.h"
#include <algorithm>
#include <array>
namespace board_centipede {
namespace {
struct PolyTables {
    std::array<u8,15> p4{};
    std::array<u8,31> p5{};
    std::array<u16,511> p9{};
    std::array<u32,131071> p17{};
    PolyTables(){
        u32 l=0;
        for(std::size_t i=0;i<p4.size();++i){l=(l<<1)|((~((l>>2)^(l>>3)))&1U);p4[i]=u8(l&0x0f);}
        l=0;
        for(std::size_t i=0;i<p5.size();++i){l=(l<<1)|((~((l>>2)^(l>>4)))&1U);p5[i]=u8(l&0x1f);}
        l=0x1ff;
        for(std::size_t i=0;i<p9.size();++i){const u32 in=(l^(l>>5))&1U;l=(l>>1)|(in<<8);p9[i]=u16(l);}
        l=0x1ffff;
        for(std::size_t i=0;i<p17.size();++i){
            const u32 in8=((l>>8)^(l>>13))&1U;
            const u32 in=l&1U;
            l>>=1;l=(l&0xff7fU)|(in8<<7);l=(in<<16)|l;p17[i]=l;
        }
    }
};
const PolyTables& polys(){static const PolyTables p;return p;}
}
Pokey::Pokey(){reset();}
void Pokey::reset(){
    r_.fill(0);count_.fill(1);level_.fill(false);
    polyClock_=sample_phase_=0;filter_state_=0;
}
int Pokey::dividerFor(int ch)const{
    const int base=(r_[8]&0x01)?114:28; // 15.7 kHz vs 63.9 kHz prescaler
    const bool hi=(ch==0&&(r_[8]&0x40))||(ch==2&&(r_[8]&0x20));
    // At the direct clock, POKEY's borrow/reset propagation contributes four
    // clocks for an unjoined 8-bit channel. At the prescaled clocks it shifts
    // phase rather than changing the (AUDF+1)*divider period.
    const int d=hi?(int(r_[ch*2])+4):((int(r_[ch*2])+1)*base);
    return std::max(1,d);
}
void Pokey::clockChannel(int ch,int clocks,u64 startPolyClock){
    if(clocks<=0)return;
    int remaining=clocks;
    const PolyTables& t=polys();
    while(remaining>0){
        int until=count_[ch];if(until<1)until=1;
        if(until>remaining){count_[ch]=until-remaining;break;}
        remaining-=until;
        const u64 eventClock=startPolyClock+u64(clocks-remaining);
        count_[ch]=dividerFor(ch);
        const u8 c=r_[ch*2+1];
        if(c&0x10){level_[ch]=true;continue;} // volume-only
        const bool gate=(c&0x80)!=0 || ((t.p5[eventClock%t.p5.size()]&1)!=0);
        if(!gate)continue;
        if(c&0x20)level_[ch]=!level_[ch];
        else if(c&0x40)level_[ch]=(t.p4[eventClock%t.p4.size()]&1)!=0;
        else if(r_[8]&0x80)level_[ch]=(t.p9[eventClock%t.p9.size()]&1)!=0;
        else level_[ch]=(t.p17[eventClock%t.p17.size()]&1)!=0;
    }
}
s16 Pokey::filteredSample(){
    int raw=0;
    for(int ch=0;ch<4;++ch){
        const int vol=r_[ch*2+1]&15;if(!vol)continue;
        raw+=(r_[ch*2+1]&0x10)?vol:(level_[ch]?vol:-vol);
    }
    raw*=360;
    raw=std::max(-30000,std::min(30000,raw));
    // Centipede's board routes POKEY through a 3.3 kOhm / 0.01 uF op-amp
    // low-pass. Q16 coefficient is 1-exp(-1/(Fs*RC)) at 192 kHz.
    filter_state_+=s32((s64(raw-filter_state_)*9568)>>16);
    return s16(std::max<s32>(-32768,std::min<s32>(32767,filter_state_)));
}
void Pokey::advanceCycles(int cycles,CentipedeAudio& out){
    if(cycles<=0)return;
    const bool running=(r_[15]&0x03)!=0;
    if(running){
        const u64 start=polyClock_;
        for(int ch=0;ch<4;++ch)clockChannel(ch,cycles,start);
        polyClock_+=u64(cycles);
    }
    sample_phase_+=u64(CentipedeAudio::SampleRate)*u64(cycles);
    while(sample_phase_>=u64(CentipedeTiming::CpuHz)){
        sample_phase_-=u64(CentipedeTiming::CpuHz);
        out.push(filteredSample());
    }
}
u8 Pokey::read(u8 reg){
    reg&=15;
    // Centipede has no POT inputs connected. RANDOM is the important readable
    // register: SKRESET holds the polynomial generator reset and yields $ff.
    if(reg==0x0a){
        if((r_[15]&0x03)==0)return 0xff;
        const PolyTables& t=polys();
        return u8((t.p17[polyClock_%t.p17.size()]>>8)&0xff);
    }
    return 0xff;
}
void Pokey::write(u8 reg,u8 d){
    reg&=15;
    const u8 old=r_[reg];
    r_[reg]=d;
    if(reg==9){
        // STIMER: reset/start all four audio counters.
        for(int i=0;i<4;++i){count_[i]=dividerFor(i);level_[i]=false;}
    }
    if(reg==15&&(d&0x03)==0){
        polyClock_=0;
        for(int i=0;i<4;++i){count_[i]=1;level_[i]=false;}
    }else if(reg==15&&(old&0x03)==0&&(d&0x03)!=0){
        polyClock_=0;
    }
}
}
