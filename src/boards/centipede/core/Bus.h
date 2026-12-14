// Created by Jacob Hodgkins
#pragma once
#include "../cpu/M6502Bus.h"
#include "Types.h"
#include <array>
namespace board_centipede { class CentipedeInput; class CentipedeVideo; class Pokey;
class Bus:public M6502Bus {
public:
    Bus();
    void attach(CentipedeInput*,CentipedeVideo*,Pokey*);
    void reset();
    void installProgram(const std::array<u8,8192>&);
    u8 cpuRead(u16)override;
    void cpuWrite(u16,u8)override;
    int takeWaitCycles()override{int n=wait_;wait_=0;return n;}
    void setVblank(bool b){vblank_=b;}
    bool flipScreen()const{return flip_;}
    bool consumeWatchdogKick(){bool b=watchdogKick_;watchdogKick_=false;return b;}
    bool consumeIrqAck(){bool b=irqAck_;irqAck_=false;return b;}
    u64 watchdogKicks()const{return watchdogKicks_;}
    u64 in1Reads()const{return in1Reads_;}
    u64 in1ActiveReads()const{return in1ActiveReads_;}
    const u8* videoRam()const{return &ram_[0x400];}
    const u8* spriteRam()const{return &ram_[0x7c0];}
    const std::array<u8,0x800>& ram()const{return ram_;}
    const std::array<u8,64>& earom()const{return earom_;}
    void setEarom(const std::array<u8,64>& data){earom_=data;}
    u64 coinCounter(int i)const{return (i>=0&&i<3)?coinCounters_[i]:0;}
    bool startLed(int i)const{return (i>=0&&i<2)?!outLatch_[3+i]:false;}
private:
    std::array<u8,0x800> ram_{};
    std::array<u8,0x2000> rom_{};
    std::array<u8,64> earom_{};
    std::array<bool,8> outLatch_{};
    std::array<u64,3> coinCounters_{};
    u8 earomAddr_=0,earomData_=0,earomOutput_=0,earomCtl_=0;
    int wait_=0;
    bool vblank_=false,flip_=false,watchdogKick_=false,irqAck_=false;
    u64 watchdogKicks_=0,in1Reads_=0,in1ActiveReads_=0;
    CentipedeInput* in_=nullptr;
    CentipedeVideo* video_=nullptr;
    Pokey* pokey_=nullptr;
}; }
