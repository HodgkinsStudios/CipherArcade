// Created by Jacob Hodgkins
#pragma once
#include "../core/Types.h"
#include <array>
#include <string>
#include <vector>
namespace board_superpacman {
class RomSet {
public:
    RomSet();
    bool loadEmbedded(std::string& error);
    const std::array<u8,0x10000>& mainRom() const { return main_; }
    const std::array<u8,0x10000>& subRom() const { return sub_; }
    const std::vector<u8>& tiles() const { return tiles_; }
    const std::vector<u8>& sprites() const { return sprites_; }
    const std::vector<u8>& paletteProm() const { return palette_; }
    const std::vector<u8>& charLookup() const { return char_lut_; }
    const std::vector<u8>& spriteLookup() const { return sprite_lut_; }
    const std::vector<u8>& waveformProm() const { return waveform_; }
private:
    std::array<u8,0x10000> main_,sub_;
    std::vector<u8> tiles_,sprites_,palette_,char_lut_,sprite_lut_,waveform_;
};
}
