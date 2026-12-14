// Created by Jacob Hodgkins
#pragma once
#include "Types.h"
#include "../input/MappyInput.h"
#include <array>

namespace board_mappy {

struct Namco58xxState {
    std::array<u8, 16> ram;
    int credits;
    u8 lastcoins;
    u8 lastbuttons;
    int coins[2];
    int coinsPerCred[2];
    int credsPerCoin[2];
};

class Namco58xx {
public:
    Namco58xx();
    void reset();
    u8 read(unsigned o) const { return 0xf0 | (ram_[o & 15] & 15); }
    void write(unsigned o, u8 v) { ram_[o & 15] = v & 15; }
    void run(MappyInput& in, bool dipChip, bool& dipSelect);

    Namco58xxState captureState() const;
    void restoreState(const Namco58xxState& state);

private:
    std::array<u8, 16> ram_;
    int credits_;
    u8 lastcoins_, lastbuttons_;
    int coins_[2], coinsPerCred_[2], credsPerCoin_[2];
    u8 inputPort(MappyInput& in, bool dipChip, bool dipSelect, int port) const;
    void handleCoins(MappyInput& in);
};

} // namespace board_mappy
