#pragma once
#include "../core/Types.h"
#include <string>
#include <vector>
namespace board_tapper {
struct TapperRomImages { std::vector<u8> maincpu, soundcpu, background, sprites, ssioProm; };
bool loadEmbeddedTapperROM(TapperRomImages& out,std::string& error);
}
