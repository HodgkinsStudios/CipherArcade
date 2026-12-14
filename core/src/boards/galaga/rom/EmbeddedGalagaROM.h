#pragma once
#include "../core/Types.h"
#include <array>
#include <string>
#include <vector>
namespace board_galaga {
struct GalagaRomImage {
    std::array<u8, 0x4000> main{};
    std::array<u8, 0x4000> sub{};
    std::array<u8, 0x4000> sound{};
    std::array<u8, 0x400> mcu51{};
    std::array<u8, 0x400> mcu54{};
    std::vector<u8> chars, sprites, palette, charLookup, spriteLookup, waveform, timing;
};
bool loadEmbeddedGalagaROM(GalagaRomImage& out, std::string& error);
}
