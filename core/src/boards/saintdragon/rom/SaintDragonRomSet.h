#pragma once
#include "../core/Types.h"
#include <array>
#include <string>
#include <vector>
namespace board_saintdragon {
struct SaintDragonRomSet {
    std::vector<u8> maincpu, audiocpu, scroll1, scroll2, scroll3, sprites, oki1, oki2, priorityProm;
    bool valid(std::string& error) const;
};
bool loadEmbeddedSaintDragonROM(SaintDragonRomSet& out, std::string& error);
}
