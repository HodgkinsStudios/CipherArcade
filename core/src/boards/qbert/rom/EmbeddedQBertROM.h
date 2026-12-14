#pragma once

// Created by Jacob Hodgkins

#include "../core/Types.h"
#include <array>
#include <string>
#include <vector>

namespace board_qbert {

struct EmbeddedQBertROM {
    std::array<u8, 0x10000> main;
    std::array<u8, 0x1000> sound;
    std::array<u8, 0x2000> bg;
    std::array<u8, 0x8000> sprites;
};

bool loadEmbeddedQBertROM(EmbeddedQBertROM& out, std::string& error);

} // namespace board_qbert
