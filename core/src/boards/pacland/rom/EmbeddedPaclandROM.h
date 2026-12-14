#pragma once
#include "../core/Types.h"
#include <vector>
#include <string>
namespace board_pacland {
struct PaclandROMData {
    std::vector<u8> fixed, banked, mcu_internal, mcu_sub, fg, bg, sprites, proms;
};
bool loadEmbeddedPaclandROM(PaclandROMData& out,std::string& error);
}
