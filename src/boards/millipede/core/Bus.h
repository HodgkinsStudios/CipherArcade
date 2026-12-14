// Created by Jacob Hodgkins
#pragma once
#include "Types.h"
#include <array>
#include <vector>

namespace board_millipede {
class MillipedeInput;
class MillipedeVideo;
class MillipedeAudio;

class Bus {
public:
    Bus();
    void attach(MillipedeInput* in,MillipedeVideo* video,MillipedeAudio* audio);
    void reset(bool cold=true);
    bool installProgram(const std::vector<u8>& rom);

    u8 read(u16 address);
    void write(u16 address,u8 data);

    void setVblank(bool v){vblank_=v;}
    bool vblank()const{return vblank_;}
    bool flipScreen()const{return out_[6];}
    bool dswSelect()const{return !out_[5];}
    bool controlSelect()const{return out_[7];}
    bool consumeIrqAck();
    int takeWaitCycles(){int n=wait_cycles_;wait_cycles_=0;return n;}
    u64 watchdogWrites()const{return watchdog_writes_;}
    u64 unmappedReads()const{return unmapped_reads_;}
    u64 unmappedWrites()const{return unmapped_writes_;}

    const u8* videoRam()const{return video_.data();}
    u8* videoRam(){return video_.data();}
    const u8* spriteRam()const{return video_.data()+0x3c0;}
    u8* spriteRam(){return video_.data()+0x3c0;}
    const std::array<u8,0x400>& workRam()const{return ram_;}
    const std::array<u8,64>& earomData()const{return earom_;}
    void setEaromData(const std::array<u8,64>& bytes){earom_=bytes;}

private:
    enum EaromLine : u8 { EaromCK=0x01, EaromC1=0x02, EaromC2=0x04, EaromCS1=0x08, EaromCS2=0x10 };
    void earomControl(u8 data);
    void earomUpdateState();
    bool earomSelected()const{return (earom_control_state_&(EaromCS1|EaromCS2))==(EaromCS1|EaromCS2);}

    MillipedeInput* input_;
    MillipedeVideo* video_dev_;
    MillipedeAudio* audio_;
    std::array<u8,0x400> ram_;
    std::array<u8,0x400> video_;
    std::array<u8,0x4000> rom_;
    std::array<u8,64> earom_;
    std::array<bool,8> out_;
    u8 earom_addr_,earom_data_,earom_control_state_;
    bool irq_ack_,vblank_;
    int wait_cycles_;
    u64 watchdog_writes_,unmapped_reads_,unmapped_writes_;
};
}
