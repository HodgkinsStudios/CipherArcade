#pragma once
#include "../core/Types.h"
#include <array>
#include <string>

namespace board_missilecommand {
bool loadEmbeddedMissileROM(std::array<u8,0x8000>& rom, std::array<u8,0x20>& prom, std::string& error);
}
