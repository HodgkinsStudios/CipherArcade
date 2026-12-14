// Created by Jacob Hodgkins
#pragma once
#include "Types.h"
#include "../input/SuperPacInput.h"
#include <array>
namespace board_pacpal {
// Pac & Pal's second custom I/O MCU. The 59XX uses the same 16-nibble
// host interface as the 56XX, but its command numbers and RAM layout differ.
class Namco59xx {
public:
 Namco59xx();
 void reset();
 void deviceReset();
 void resetLineAsserted();
 u8 read(unsigned o)const{return u8(0xf0|(ram_[o&15]&15));}
 void write(unsigned o,u8 v){ram_[o&15]=v&15;}
 void run(SuperPacInput& in,bool& dipSelect);
private:
 std::array<u8,16> ram_;
 u8 inputPort(const SuperPacInput& in,bool dipSelect,int port)const;
};
}
