#pragma once
// Created by Jacob Hodgkins
#include "../core/Types.h"
#include "../rom/EmbeddedDonkeyKong3ROM.h"
#include <array>
#include <vector>
namespace board_donkeykong3 {
class DonkeyKong3Video {
public:
 static const int NativeWidth=224, NativeHeight=256;
 DonkeyKong3Video(); void reset(); void installRom(const EmbeddedDonkeyKong3RomSet* rom);
 void render(const std::array<u8,0x400>& vr,const std::array<u8,0x400>& sr,int pal,int sprBank,int gfxBank,bool flip);
 void renderScanline(int raw,const std::array<u8,0x400>& vr,const std::array<u8,0x400>& sr,int pal,int sprBank,int gfxBank,bool flip);
 const std::vector<u32>& framebuffer() const{return framebuffer_;}
 u8 decodedCharPixel(int c,int x,int y) const; u8 decodedSpritePixel(int c,int x,int y) const;
 u32 paletteColor(int i) const{return (i>=0&&i<256)?palette_[i]:0xff000000u;}
 u8 tileColorCode(int i) const{return (i>=0&&i<0x400)?tile_color_code_[i]:0;}
private:
 void buildPalette(); void buildGraphicsCache();
 const EmbeddedDonkeyKong3RomSet* rom_; std::array<u32,256> palette_;
 std::array<u8,512*64> chars_; std::array<u8,256*256> sprites_; std::array<u8,0x400> tile_color_code_;
 std::vector<u32> framebuffer_;
};
}
