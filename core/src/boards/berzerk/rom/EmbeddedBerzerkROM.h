#pragma once
#include "../core/Types.h"
#include <vector>
#include <string>
namespace board_berzerk {
struct BerzerkROMImage { std::vector<u8> program; std::vector<u8> speech; };
bool loadEmbeddedBerzerkROM(BerzerkROMImage& image, std::string& error);
}
