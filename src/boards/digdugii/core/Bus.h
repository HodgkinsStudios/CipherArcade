// Created by Jacob Hodgkins

#pragma once
#include "Types.h"
#include "../cpu/M6809.h"
#include "../rom/RomSet.h"
#include "../audio/Namco15xxAudio.h"
#include "../input/DigDug2Input.h"
#include "../io/NamcoIO.h"
#include <array>
namespace board_digdugii {
class DigDug2Bus {
public:
    class Endpoint : public M6809Bus {
    public:
        Endpoint(DigDug2Bus& owner,bool main):owner_(owner),main_(main),cycle_(0){}
        u8 read8(u16 a) override { return main_?owner_.readMain(a):owner_.readSub(a); }
        void write8(u16 a,u8 v) override { if(main_)owner_.writeMain(a,v,cycle_);else owner_.writeSub(a,v,cycle_); }
        void setCycle(u64 c){cycle_=c;}
        u64 cycle()const{return cycle_;}
    private: DigDug2Bus&owner_;bool main_;u64 cycle_;
    };
    DigDug2Bus(Namco15xxAudio& audio,DigDug2Input& input);
    void installROM(const DigDug2RomSet* rom){rom_=rom;}
    void reset();
    Endpoint& mainEndpoint(){return mainEp_;}
    Endpoint& subEndpoint(){return subEp_;}
    void assertVBlankIRQs();
    void runCustomIO(){io0_.run();io1_.run();}
    bool mainIRQ()const{return mainIrqAsserted_;}
    bool subIRQ()const{return subIrqAsserted_;}
    bool subReset()const{return subReset_;}
    u8 scroll()const{return scroll_;}
    bool flip()const{return flip_;}
    const std::array<u8,0x1000>&videoRam()const{return videoRam_;}
    const std::array<u8,0x1800>&workRam()const{return workRam_;}
private:
    Namco15xxAudio&audio_;DigDug2Input&input_;NamcoIO io0_,io1_;const DigDug2RomSet*rom_;
    Endpoint mainEp_,subEp_;
    std::array<u8,0x1000>videoRam_;std::array<u8,0x1800>workRam_;std::array<u8,0x400>soundMem_;
    std::array<bool,8>latch_;
    u8 scroll_;bool flip_,mainIrqMask_,subIrqMask_,mainIrqAsserted_,subIrqAsserted_,subReset_;
    u8 readMain(u16 a);void writeMain(u16 a,u8 v,u64 cycle);u8 readSub(u16 a);void writeSub(u16 a,u8 v,u64 cycle);void writeLatch(u16 offset,u64 cycle);
};
}
