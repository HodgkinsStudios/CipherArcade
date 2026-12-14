#pragma once
#include "../core/Types.h"
#include <string>
#include <vector>

namespace board_tetris {
bool loadEmbeddedTetrisROM(std::vector<u8>& program, std::vector<u8>& tiles, std::string& error);
}
