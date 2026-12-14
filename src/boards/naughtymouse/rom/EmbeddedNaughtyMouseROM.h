#pragma once

#include <string>

namespace board_naughtymouse {
class RomSet;

// Loads Naughty Mouse (set 1) ROM bytes linked into the executable at build
// time. The source package contains no ROM bytes: scripts/build.sh validates
// the user's root rom/ directory before GNU assembler .incbin directives run.
bool loadEmbeddedNaughtyMouseROM(RomSet& romSet, std::string& error);
}
