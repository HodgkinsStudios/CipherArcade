#pragma once
#include "../core/Types.h"
#include <array>
#include <string>

namespace board_dokidokipenguinland {
bool loadEmbeddedDokiROM(std::array<u8, 0xC000>& out, std::string& error);
}
