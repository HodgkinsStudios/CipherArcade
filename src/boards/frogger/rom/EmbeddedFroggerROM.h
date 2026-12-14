#pragma once

#include <array>
#include <string>
#include <vector>
#include "../core/Types.h"

namespace board_frogger {

struct EmbeddedFroggerROM {
    std::array<u8, 0x4000> main_program;
    std::array<u8, 0x2000> sound_program;
    std::vector<u8> graphics;
    std::vector<u8> color_prom;
};

bool loadEmbeddedFroggerROM(EmbeddedFroggerROM& out, std::string& error);

} // namespace board_frogger
