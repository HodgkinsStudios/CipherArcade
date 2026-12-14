// Created by Jacob Hodgkins

#pragma once
#include "../core/Types.h"
#include <array>
#include <string>
#include <vector>

namespace board_digdugii {
struct DigDug2RomSet {
    std::array<u8, 0x10000> mainCpu;
    std::array<u8, 0x10000> subCpu;
    std::array<u8, 0x1000> tiles;
    std::array<u8, 0x8000> sprites;
    std::array<u8, 0x20> paletteProm;
    std::array<u8, 0x100> charLookupProm;
    std::array<u8, 0x100> spriteLookupProm;
    std::array<u8, 0x100> soundProm;
    DigDug2RomSet();
};

bool loadEmbeddedDigDug2ROM(DigDug2RomSet& out, std::string& error);
}
