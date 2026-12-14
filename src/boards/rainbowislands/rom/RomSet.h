#pragma once
#include "../core/Types.h"
#include <string>
#include <vector>
namespace board_rainbowislands {
class RainbowRomSet {
public:
 bool load(std::string& error);
 const std::vector<u8>& main() const { return main_; }
 const std::vector<u8>& sound() const { return sound_; }
 const std::vector<u8>& tiles() const { return tiles_; }
 const std::vector<u8>& sprites() const { return sprites_; }
private:
 std::vector<u8> main_, sound_, tiles_, sprites_;
};
}
