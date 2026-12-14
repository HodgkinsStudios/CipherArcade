#pragma once
// Created by Jacob Hodgkins
#include "../core/Types.h"
#include <array>
#include <string>
namespace board_donkeykong3 {
struct EmbeddedDonkeyKong3RomSet {
    std::array<u8,0xA000> main;
    std::array<u8,0x2000> sound1;
    std::array<u8,0x2000> sound2;
    std::array<u8,0x2000> chars;
    std::array<u8,0x4000> sprites;
    std::array<u8,0x500> proms;
    std::array<u8,0x20> addrProm;
};
bool loadEmbeddedDonkeyKong3RomSet(EmbeddedDonkeyKong3RomSet& out,std::string& error);
}
