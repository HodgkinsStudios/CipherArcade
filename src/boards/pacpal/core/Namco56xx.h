// Created by Jacob Hodgkins
#pragma once
#include "Types.h"
#include "../input/SuperPacInput.h"
#include <array>
namespace board_pacpal {
class Namco56xx {
public:
 Namco56xx();
 void reset();              // cold/power reset used by the standalone machine
 void deviceReset();        // MAME device_reset: clear 16-nibble RAM + internal line-reset state
 void resetLineAsserted();  // physical /RESET input: preserve RAM and input edge history
 u8 read(unsigned o)const{return u8(0xf0|(ram_[o&15]&15));}
 u8 outputA()const{return output_a_;}
 void write(unsigned o,u8 v){ram_[o&15]=v&15;}
 void run(SuperPacInput& in,bool dipChip,bool& dipSelect);
private:
 std::array<u8,16> ram_;
 u8 output_a_;
 int credits_;u8 lastcoins_,lastbuttons_;
 int coins_[2],coinsPerCred_[2],credsPerCoin_[2];
 u8 inputPort(SuperPacInput& in,bool dipChip,bool dipSelect,int port)const;
 void handleCoins(SuperPacInput& in,bool dipChip,bool dipSelect);
};
}
