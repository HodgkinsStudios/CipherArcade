#pragma once

#include <string>

namespace board_mspacman {
class RomSet;

// Loads the canonical Ms. Pac-Man ROM bytes linked into the executable at build time.
// Created by Jacob Hodgkins.
bool loadEmbeddedMsPacmanROM(RomSet& romSet, std::string& error);
}
