// Created by Jacob Hodgkins
#pragma once
#include "Types.h"
#include "Namco58xx.h"
#include "../cpu/M6809.h"
#include <array>

namespace board_mappy {
class RomSet; class MappyAudio; class MappyInput;

struct BusStateSnapshot {
    std::array<u8,0x1000> video;
    std::array<u8,0x1800> work;
    std::array<u8,0x400> sound;
    Namco58xxState io0;
    Namco58xxState io1;
    bool dip_select;
    bool main_irq;
    bool sub_irq;
    bool flip;
    bool sound_enable;
    bool io_reset;
    bool sub_reset;
    int scroll;
    u64 watchdog_writes;
};

class Bus final : public M6809Bus {
public:
 Bus();
 void connect(const RomSet*rom,MappyAudio*audio,MappyInput*input,M6809*mainCpu,M6809*subCpu);
 void reset();
 u8 cpuRead(bool subCpu,u16 a) override;
 void cpuWrite(bool subCpu,u16 a,u8 v) override;
 void runCustomIO();

 const std::array<u8,0x1000>& videoRam()const{return video_;}
 const std::array<u8,0x1800>& workRam()const{return work_;}
 const std::array<u8,0x400>& soundRam()const{return sound_;}
 int scroll()const{return scroll_;}
 bool flip()const{return flip_;}
 bool mainIrqEnabled()const{return main_irq_;}
 bool subIrqEnabled()const{return sub_irq_;}
 bool subReset()const{return sub_reset_;}
 bool ioReset()const{return io_reset_;}
 bool soundEnabled()const{return sound_enable_;}
 u64 watchdogWrites()const{return watchdog_writes_;}

 // Mappy plugin API exposes the main CPU's memory view.
 int peek8(u16 address) { return static_cast<int>(cpuRead(false, address)); }
 void write8(u16 address, u8 value) { cpuWrite(false, address, value); }

 BusStateSnapshot captureState() const;
 void restoreState(const BusStateSnapshot& state);

private:
 void latchWrite(u16 offset); void soundWrite(unsigned o,u8 v);
 const RomSet*rom_;const u8*mainRom_;const u8*subRom_;MappyAudio*audio_;MappyInput*input_;M6809*mainCpu_;M6809*subCpu_;
 std::array<u8,0x1000>video_;std::array<u8,0x1800>work_;std::array<u8,0x400>sound_;
 Namco58xx io0_,io1_;bool dip_select_,main_irq_,sub_irq_,flip_,sound_enable_,io_reset_,sub_reset_;int scroll_;u64 watchdog_writes_;
};
} // namespace board_mappy
