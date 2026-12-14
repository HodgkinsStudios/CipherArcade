#pragma once
#include "../core/Types.h"
#include <array>
#include <string>

namespace board_polepositionii {

// Shared Pole Position-family hardware regions, sized for Pole Position II.
// PP2 doubles the alphanumeric/background graphics ROMs to 0x2000 bytes and
// fills all four 0x2000-byte banks of the large-motion-object region.
struct PolePositionROM {
    std::array<u8,0x3000> maincpu;
    std::array<u8,0x8000> sub1;
    std::array<u8,0x8000> sub2;
    std::array<u8,0x2000> chars;
    std::array<u8,0x2000> tiles;
    std::array<u8,0x4000> sprites;
    std::array<u8,0x10000> bigsprites;
    std::array<u8,0x5000> road;
    std::array<u8,0x1000> scalelut;
    std::array<u8,0x1040> proms;
    std::array<u8,0x100> namco;
    std::array<u8,0x4000> engine;
    std::array<u8,0x8000> voice52;
    std::array<u8,0x100> sync;
    std::array<u8,0x400> mcu51;
    std::array<u8,0x400> mcu52;
    std::array<u8,0x400> mcu53;
    std::array<u8,0x400> mcu54;
    PolePositionROM();
};

bool loadEmbeddedPolePositionIIROM(PolePositionROM& rom, std::string& error);
}
