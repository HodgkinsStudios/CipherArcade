#pragma once
#include "../core/Types.h"
#include <vector>
#include <string>

namespace board_pacmania {
struct PacmaniaRomRegions {
    std::vector<u8> mainrom, audiocpu, mcu, voice, mask, chars, sprites;
};
class EmbeddedPacmaniaROM {
public:
    static bool buildRegions(PacmaniaRomRegions& out, std::string& error);
    static std::size_t embeddedSize();
};
}
