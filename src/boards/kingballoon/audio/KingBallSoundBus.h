#pragma once
#include "../cpu/Z80Bus.h"
#include <array>
#include <vector>
namespace board_kingballoon {
class KingBallAudio;
class KingBallSoundBus:public Z80Bus{
public:
    KingBallSoundBus();
    void connect(KingBallAudio* audio){audio_=audio;}
    bool installROM(const std::vector<u8>& rom);
    void powerOnReset();
    void reset();
    void setLatch(u8 v){latch_=v;}
    u8 latch() const{return latch_;}
    u8 read8(u16 a) override; void write8(u16 a,u8 v) override;
    u8 ioRead(u16 p) override; void ioWrite(u16 p,u8 v) override;
private:
    std::array<u8,0x2000> rom_; std::array<u8,0x400> ram_; KingBallAudio* audio_; u8 latch_;
};
}
