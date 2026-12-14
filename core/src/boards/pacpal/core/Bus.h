// Created by Jacob Hodgkins
#pragma once
#include "Types.h"
#include "Namco56xx.h"
#include "Namco59xx.h"
#include "../cpu/M6809.h"
#include <array>
namespace board_pacpal {
class RomSet; class SuperPacAudio; class SuperPacInput;
class Bus final : public M6809Bus {
public:
 Bus(); void connect(const RomSet*rom,SuperPacAudio*audio,SuperPacInput*input,M6809*mainCpu,M6809*subCpu); void reset(); void softReset();
 u8 cpuRead(bool subCpu,u16 a) override; void cpuWrite(bool subCpu,u16 a,u8 v) override;
 void runCustomIO();
 const std::array<u8,0x800>& videoRam()const{return video_;}
 const std::array<u8,0x1800>& workRam()const{return work_;}
 const std::array<u8,0x400>& soundRam()const{return sound_;}
 bool flip()const{return flip_;}
 bool mainIrqEnabled()const{return main_irq_;} bool subIrqEnabled()const{return sub_irq_;}
 bool subReset()const{return sub_reset_;} bool ioReset()const{return io_reset_;} bool soundEnabled()const{return sound_enable_;}
 u64 watchdogWrites()const{return watchdog_writes_;}
 u8 io0OutputA()const{return io0_.outputA();}
 bool startLamp1()const{return (io0_.outputA()&1)!=0;}
 bool startLamp2()const{return (io0_.outputA()&2)!=0;}
 bool coinLockout()const{return (io0_.outputA()&4)!=0;}
 bool coinCounterLine()const{return (io0_.outputA()&8)==0;}
private:
 void latchWrite(u16 offset); void soundWrite(unsigned o,u8 v);
 const RomSet*rom_;const u8*mainRom_;const u8*subRom_;SuperPacAudio*audio_;SuperPacInput*input_;M6809*mainCpu_;M6809*subCpu_;
 std::array<u8,0x800>video_;std::array<u8,0x1800>work_;std::array<u8,0x400>sound_;
 Namco56xx io0_;Namco59xx io1_;bool dip_select_,main_irq_,sub_irq_,flip_,sound_enable_,io_reset_,sub_reset_;u64 watchdog_writes_;
};
}
