// Created by Jacob Hodgkins.
#pragma once
#include "../core/Types.h"
#include <string>
#include <vector>
namespace board_galaxian {
struct EmbeddedGalaxianSet { std::vector<u8> program, graphics, colorProm; };
bool loadEmbeddedGalaxianSet(EmbeddedGalaxianSet& out, std::string& error);
}
