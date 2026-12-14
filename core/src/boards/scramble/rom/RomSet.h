#pragma once
#include "../core/Types.h"
#include <array>
#include <string>
#include <vector>

namespace board_scramble {
struct RomMemoryFile { std::string name; const unsigned char* data; std::size_t size; };
class RomSet {
public:
    RomSet();
    bool loadMemory(const std::vector<RomMemoryFile>& files, std::string& error);
    const std::array<u8,0x4000>& mainRom() const { return main_rom_; }
    const std::array<u8,0x3000>& soundRom() const { return sound_rom_; }
    const std::array<u8,0x1000>& gfxRom() const { return gfx_rom_; }
    const std::array<u8,0x20>& colorProm() const { return color_prom_; }
private:
    std::array<u8,0x4000> main_rom_;
    std::array<u8,0x3000> sound_rom_;
    std::array<u8,0x1000> gfx_rom_;
    std::array<u8,0x20> color_prom_;
};
} // namespace board_scramble
