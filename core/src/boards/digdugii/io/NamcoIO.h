// Created by Jacob Hodgkins

#pragma once
#include "../core/Types.h"
#include <array>
namespace board_digdugii {
class DigDug2Input;
class NamcoIO {
public:
    enum Type { Type56, Type58 };
    NamcoIO(Type type, DigDug2Input& input, bool playerChip);
    void resetDevice();
    void setReset(bool asserted);
    bool resetAsserted() const { return reset_; }
    u8 read(u8 offset) const { return static_cast<u8>(0xf0 | (ram_[offset & 0x0f] & 0x0f)); }
    void write(u8 offset,u8 value) { ram_[offset & 0x0f]=value&0x0f; }
    void run();
    const std::array<u8,16>& ram() const { return ram_; }
private:
    Type type_;
    DigDug2Input& input_;
    bool playerChip_;
    bool reset_;
    bool dipSelect_;
    std::array<u8,16> ram_;
    int credits_,coins_[2],coinsPerCredit_[2],creditsPerCoin_[2];
    u8 lastCoins_,lastButtons_;

    u8 inputNibble(int index) const;
    void outputNibble(int index,u8 value);
    void handleCoins(int swap);
    void run56();
    void run58();
};
}
