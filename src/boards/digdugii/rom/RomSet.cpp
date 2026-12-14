// Created by Jacob Hodgkins

#include "RomSet.h"
#include <algorithm>
namespace board_digdugii {
DigDug2RomSet::DigDug2RomSet() {
    mainCpu.fill(0xff); subCpu.fill(0xff); tiles.fill(0); sprites.fill(0);
    paletteProm.fill(0); charLookupProm.fill(0); spriteLookupProm.fill(0); soundProm.fill(0);
}
}
