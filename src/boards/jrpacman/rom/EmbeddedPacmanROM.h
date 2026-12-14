#pragma once
#include <string>
namespace board_jrpacman {
class RomSet;
// Loads the canonical Bally/Midway Jr. Pac-Man 11/9/83 ROM set that is linked
// directly into the executable by assembler .incbin directives.
bool loadEmbeddedPacmanROM(RomSet& romSet, std::string& error);
}
