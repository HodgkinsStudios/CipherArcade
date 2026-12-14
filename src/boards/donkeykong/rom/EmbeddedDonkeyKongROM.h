#pragma once
#include "../core/Types.h"
#include <array>
#include <string>
namespace board_donkeykong {
struct EmbeddedDonkeyKongRomSet {
    std::array<u8, 0x5000> main;
    std::array<u8, 0x1800> sound;
    std::array<u8, 0x1000> chars;
    std::array<u8, 0x2000> sprites;
    std::array<u8, 0x0300> proms;
};
bool loadEmbeddedDonkeyKongRomSet(EmbeddedDonkeyKongRomSet& out, std::string& error);
} // namespace board_donkeykong
