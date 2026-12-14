// Created by Jacob Hodgkins
#include "Bus.h"
#include "../input/CentipedeInput.h"
#include "../video/CentipedeVideo.h"
#include "../audio/Pokey.h"
namespace board_centipede {
Bus::Bus(){
    earom_.fill(0xff); // erased ER2055 on first launch only
    coinCounters_.fill(0);
    reset();
}
void Bus::attach(CentipedeInput*i,CentipedeVideo*v,Pokey*p){in_=i;video_=v;pokey_=p;}
void Bus::reset(){
    ram_.fill(0);
    // EAROM is nonvolatile and therefore deliberately survives a machine Reset.
    earomAddr_=earomData_=earomOutput_=earomCtl_=0;
    outLatch_.fill(false);
    wait_=0;
    vblank_=flip_=watchdogKick_=irqAck_=false;
    watchdogKicks_=0;
    in1Reads_=in1ActiveReads_=0;
}
void Bus::installProgram(const std::array<u8,8192>&r){rom_=r;}
u8 Bus::cpuRead(u16 aa){
    const u16 a=aa&0x3fff;
    if(a<0x800){
        if(a>=0x400&&a<0x7c0)++wait_; // playfield RAM access runs at half bus rate
        return ram_[a];
    }
    if(a==0x800)return in_?in_->readDSW1():0xff;
    if(a==0x801)return in_?in_->readDSW2():0xff;
    if(a==0xc00)return in_?in_->readIN0(vblank_,flip_):0xff;
    if(a==0xc01){++in1Reads_;const u8 v=in_?in_->readIN1():0xff;if(v!=0xff)++in1ActiveReads_;return v;}
    if(a==0xc02)return in_?in_->readIN2(flip_):0xff;
    if(a==0xc03)return in_?in_->readIN3():0xff;
    if(a>=0x1000&&a<=0x100f)return pokey_?pokey_->read(a&15):0xff;
    if(a>=0x1700&&a<=0x173f)return earomOutput_;
    if(a>=0x2000)return rom_[a-0x2000];
    return 0xff;
}
void Bus::cpuWrite(u16 aa,u8 d){
    const u16 a=aa&0x3fff;
    if(a<0x800){
        if(a>=0x400&&a<0x7c0)++wait_;
        ram_[a]=d;
        return;
    }
    if(a>=0x1000&&a<=0x100f){if(pokey_)pokey_->write(a&15,d);return;}
    if(a>=0x1400&&a<=0x140f){if(video_)video_->writePalette(a&15,d);return;}
    if(a>=0x1600&&a<=0x163f){earomAddr_=u8(a&0x3f);earomData_=d;return;}
    if(a==0x1680){
        // GI ER2055: CK=D0, C1=/D1, C2=D2, CS1=D3, CS2 tied selected.
        const u8 old=earomCtl_;
        const bool selected=(d&0x08)!=0;
        const bool c1=(d&0x02)==0;
        const bool c2=(d&0x04)!=0;
        const auto update=[&](){
            if(!selected||c1)return;       // C1=1 is read mode
            if(c2)earom_[earomAddr_]=0xff; // erase
            else earom_[earomAddr_]&=earomData_; // write (requires erased bits)
        };
        if(selected&&((old&0x0e)!=(d&0x0e)))update();
        if(selected&&(old&0x01)&&!(d&0x01)){
            if(c1)earomOutput_=earom_[earomAddr_];
            update();
        }
        earomCtl_=d;
        return;
    }
    if(a==0x1800){irqAck_=true;return;}
    if(a>=0x1c00&&a<=0x1c07){
        const int q=a&7;
        const bool state=(d&0x80)!=0;
        const bool old=outLatch_[q];
        outLatch_[q]=state;
        if(q<3&&!old&&state)++coinCounters_[q];
        if(q==7)flip_=state;
        return;
    }
    if(a==0x2000){watchdogKick_=true;++watchdogKicks_;return;}
    // Present on the Atari schematic. The game itself normally does not use it.
    if(a==0x2400){if(in_)in_->clearTrackballCounters();return;}
}
}
