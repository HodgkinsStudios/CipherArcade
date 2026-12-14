#pragma once
#include "../cpu/Z80Bus.h"
#include "Types.h"
#include <array>
#include <vector>
namespace board_tapper {
class Z80; class SsioAudio; class TapperInput;
class SsioBus : public Z80Bus {
public:
    SsioBus();
    void connect(Z80* cpu,SsioAudio* audio,TapperInput* input);
    bool installROM(const std::vector<u8>& r);
    void reset(bool cold);
    void advanceCpuCycles(int cycles);
    void writeLatch(int n,u8 v){if(n>=0&&n<4)latch_[n]=v;}
    u8 status() const{return status_;}
    u8 read8(u16 a) override; void write8(u16 a,u8 v) override;
    u8 ioRead(u16) override{return 0xff;} void ioWrite(u16,u8) override{}
private:
    Z80* cpu_; SsioAudio* audio_; TapperInput* input_;
    std::array<u8,0x4000> rom_{}; std::array<u8,0x400> ram_{}; std::array<u8,4> latch_{};
    u8 status_,dividerCount_; int dividerAccum_;
};
}
