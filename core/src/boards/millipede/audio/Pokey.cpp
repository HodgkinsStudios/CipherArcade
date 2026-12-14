// Created by Jacob Hodgkins
#include "Pokey.h"
#include <algorithm>

namespace board_millipede {
namespace {

template<std::size_t N>
std::array<u32,N> makePoly45(int bits){
    std::array<u32,N> out{};
    const u32 mask=(1u<<bits)-1u;
    u32 lfsr=0;
    const int xorbit=bits-1;
    for(std::size_t i=0;i<N;++i){
        lfsr=(lfsr<<1) | ((~((lfsr>>2)^(lfsr>>xorbit)))&1u);
        out[i]=lfsr&mask;
    }
    return out;
}

std::array<u32,511> makePoly9(){
    std::array<u32,511> out{};
    u32 lfsr=0x1ff;
    for(std::size_t i=0;i<out.size();++i){
        const u32 in=((lfsr>>0)^(lfsr>>5))&1u;
        lfsr=(lfsr>>1)|(in<<8);
        out[i]=lfsr;
    }
    return out;
}

std::vector<u32> makePoly17(){
    std::vector<u32> out(0x1ffff);
    u32 lfsr=0x1ffff;
    for(std::size_t i=0;i<out.size();++i){
        const u32 in8=((lfsr>>8)^(lfsr>>13))&1u;
        const u32 in=lfsr&1u;
        lfsr>>=1;
        lfsr=(lfsr&0xff7fu)|(in8<<7);
        lfsr=(in<<16)|lfsr;
        out[i]=lfsr;
    }
    return out;
}

} // namespace

const std::array<u32,15>& Pokey::poly4Table(){static const auto t=makePoly45<15>(4);return t;}
const std::array<u32,31>& Pokey::poly5Table(){static const auto t=makePoly45<31>(5);return t;}
const std::array<u32,511>& Pokey::poly9Table(){static const auto t=makePoly9();return t;}
const std::vector<u32>& Pokey::poly17Table(){static const auto t=makePoly17();return t;}

Pokey::Pokey(){
    // Force construction once, outside the audio hot path.
    (void)poly4Table();(void)poly5Table();(void)poly9Table();(void)poly17Table();
    reset();
}

void Pokey::reset(){
    for(auto& c:ch_){c=Channel{};c.audc=0xb0;}
    audctl_=0;
    external_allpot_=0xff;
    internal_allpot_=0;
    kbcode_=0x09;
    serin_=0xff;
    irqst_=IRQ_SEROC;
    irqen_=0;
    skstat_=0;
    skctl_=0;
    clock28_=clock114_=0;
    p4_=p5_=p9_=p17_=0;
}

void Pokey::resetChannel(int ch){
    Channel& c=ch_[ch&3];
    c.counter=static_cast<int>(c.audf^0xffu);
    c.borrow=0;
}

void Pokey::incChannel(int ch,int borrowCycles){
    Channel& c=ch_[ch&3];
    c.counter=(c.counter+1)&0xff;
    if(c.counter==0&&c.borrow==0){
        c.borrow=borrowCycles;
        const u8 mask=ch==0?IRQ_TIMR1:(ch==1?IRQ_TIMR2:(ch==3?IRQ_TIMR4:0));
        if(mask&&(irqen_&mask))irqst_|=mask;
    }
}

bool Pokey::checkBorrow(int ch){
    Channel& c=ch_[ch&3];
    if(c.borrow<=0)return false;
    --c.borrow;
    return c.borrow==0;
}

void Pokey::processChannel(int ch){
    Channel& c=ch_[ch&3];
    const bool gate=(c.audc&AUDC_NOTPOLY5)!=0 || ((poly5Table()[p5_]&1u)!=0);
    if(!gate)return;
    if(c.audc&AUDC_PURE)c.output^=1u;
    else if(c.audc&AUDC_POLY4)c.output=static_cast<u8>(poly4Table()[p4_]&1u);
    else if(audctl_&AUDCTL_POLY9)c.output=static_cast<u8>(poly9Table()[p9_]&1u);
    else c.output=static_cast<u8>(poly17Table()[p17_]&1u);
}

void Pokey::stimer(){
    for(int i=0;i<4;++i){
        resetChannel(i);
        ch_[i].output=0;
        ch_[i].filter_sample=static_cast<u8>(i<2?1:0);
    }
}

void Pokey::resetSerialState(){
    irqen_=0;
    irqst_=static_cast<u8>(irqst_&IRQ_SEROC);
    skstat_=0;
    p4_=p5_=p9_=p17_=0;
    clock28_=clock114_=0;
}

u8 Pokey::read(u8 reg){
    switch(reg&0x0f){
        case 0:case 1:case 2:case 3:case 4:case 5:case 6:case 7:
            // No paddle capacitors are connected on Millipede.
            return 0xff;
        case 8:
            // With SKRESET asserted POKEY exposes its internal ALLPOT latch;
            // otherwise Millipede's DIP bank is wired to the ALLPOT pins.
            if((skctl_&SK_RESET)==0)return internal_allpot_;
            internal_allpot_=external_allpot_;
            return internal_allpot_;
        case 9:return kbcode_;
        case 10:
            return (audctl_&AUDCTL_POLY9)
                ? static_cast<u8>(poly9Table()[p9_]&0xffu)
                : static_cast<u8>((poly17Table()[p17_]>>8)&0xffu);
        case 13:return serin_;
        case 14:return static_cast<u8>(irqst_^0xffu);
        case 15:return static_cast<u8>(skstat_^0xffu);
        default:return 0xff;
    }
}

void Pokey::write(u8 reg,u8 data){
    switch(reg&0x0f){
        case 0:ch_[0].audf=data;break;
        case 1:ch_[0].audc=data;break;
        case 2:ch_[1].audf=data;break;
        case 3:ch_[1].audc=data;break;
        case 4:ch_[2].audf=data;break;
        case 5:ch_[2].audc=data;break;
        case 6:ch_[3].audf=data;break;
        case 7:ch_[3].audc=data;break;
        case 8:audctl_=data;break;
        case 9:stimer();break;
        case 10: // SKREST clears serial/keyboard error flags; idle board has none.
            skstat_=0;
            break;
        case 11: // POTGO - all disconnected pots finish as open/high.
            internal_allpot_=0;
            break;
        case 13: // SEROUT is not connected on the Millipede PCB.
            break;
        case 14:
            // IRQST is active-low externally.  Preserve SEROC semantics and
            // clear status sources which software just disabled.
            irqst_=static_cast<u8>(irqst_&(IRQ_SEROC|data));
            irqen_=data;
            break;
        case 15:
            if(data==skctl_)break;
            skctl_=data;
            if((data&SK_RESET)==0)resetSerialState();
            break;
        default:break;
    }
}

void Pokey::tickOne(){
    if(skctl_&SK_RESET){
        // Fixed polynomial periods avoid repeated local-static table accessor
        // calls in this 1.512 MHz hot path. The lookup tables themselves are
        // still used when a channel actually needs polynomial output.
        if(++p4_>=15u)p4_=0;
        if(++p5_>=31u)p5_=0;
        if(++p9_>=511u)p9_=0;
        if(++p17_>=0x1ffffu)p17_=0;

        bool clk28=false,clk114=false;
        if(++clock28_>=28){clock28_=0;clk28=true;}
        if(++clock114_>=114){clock114_=0;clk114=true;}
        const bool base=(audctl_&AUDCTL_CLK_15KHZ)?clk114:clk28;

        if(audctl_&AUDCTL_CH1_HICLK)
            incChannel(0,(audctl_&AUDCTL_CH12_JOINED)?7:4);
        else if(base)incChannel(0,1);

        if(audctl_&AUDCTL_CH3_HICLK)
            incChannel(2,(audctl_&AUDCTL_CH34_JOINED)?7:4);
        else if(base)incChannel(2,1);

        if(base){
            if((audctl_&AUDCTL_CH12_JOINED)==0)incChannel(1,1);
            if((audctl_&AUDCTL_CH34_JOINED)==0)incChannel(3,1);
        }
    }

    // Borrow processing order follows the chip implementation used by MAME.
    if(checkBorrow(2)){
        if(audctl_&AUDCTL_CH34_JOINED)incChannel(3,1); else resetChannel(2);
        processChannel(2);
        if(audctl_&AUDCTL_CH1_FILTER)ch_[0].filter_sample=ch_[0].output;
        else ch_[0].filter_sample=1;
    }
    if(checkBorrow(3)){
        if(audctl_&AUDCTL_CH34_JOINED)resetChannel(2);
        resetChannel(3);
        processChannel(3);
        if(audctl_&AUDCTL_CH2_FILTER)ch_[1].filter_sample=ch_[1].output;
        else ch_[1].filter_sample=1;
    }
    if(checkBorrow(0)){
        if(audctl_&AUDCTL_CH12_JOINED)incChannel(1,1); else resetChannel(0);
        processChannel(0);
    }
    if(checkBorrow(1)){
        if(audctl_&AUDCTL_CH12_JOINED)resetChannel(0);
        resetChannel(1);
        processChannel(1);
    }
}

s32 Pokey::sample192k()const{
    int volumeSum=0;
    for(int i=0;i<4;++i){
        const Channel& c=ch_[i];
        const bool active=(c.output^c.filter_sample)!=0 || (c.audc&AUDC_VOLONLY)!=0;
        if(active)volumeSum+=c.audc&AUDC_VOLUME_MASK;
    }
    // MAME legacy POKEY gain is 32767/11/4 ~= 744 per volume step.
    // Millipede routes each of its two POKEYs at 0.50 to the mono speaker.
    return static_cast<s32>(volumeSum*372);
}

} // namespace board_millipede
