#pragma once
#include "../core/Types.h"
#include <array>
namespace board_rainbowislands {
class RainbowInput;
class RainbowCChip {
public:
 RainbowCChip();
 void reset();
 void tick60(const RainbowInput&);
 u8 read(u16 off) const;
 void write(u16 off,u8 v);
 void bank(u8 b){bank_=b&7;}
 u8 control() const{return asic_[1];}
 // 68000-side C-Chip ASIC window (0x800800-0x800fff).
 u8 asicRead(u16 off) const;
 void asicWrite(u16 off,u8 v);
 u64 coinCounter(int chute) const{return coin_counter_[chute&1];}
 bool coinLocked(int chute) const{return (ram_[0][8] & (chute ? 0x80 : 0x40)) != 0;}
private:
 std::array<std::array<u8,0x400>,8> ram_{};
 std::array<u8,4> asic_{};
 std::array<u64,2> coin_counter_{};
 u8 bank_=0;
 u8 last_counter_lines_=0;
 u32 goal_rng_=0x6d2b79f5u;
 void roundData(); void worldData(); void goalData();
};
}
