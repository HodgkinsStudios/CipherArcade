// Created by Jacob Hodgkins
#pragma once
#include "../core/Types.h"
#include <array>
#include <vector>

namespace board_millipede {
class MillipedeVideo {
public:
    // Cabinet orientation: MAME's ROT270 turns the 256x240 raster into 240x256.
    static constexpr int NativeWidth=240;
    static constexpr int NativeHeight=256;
    static constexpr int RasterWidth=256;
    static constexpr int RasterHeight=240;

    MillipedeVideo();
    void reset();
    void setGfx(const std::vector<u8>& bytes);
    void writePalette(u8 offset,u8 data);
    u8 paletteRam(u8 offset)const{return palette_ram_[offset&0x1f];}
    void render(const u8* videoRam,const u8* spriteRam,bool flipScreen);
    const std::vector<u32>& framebuffer()const{return framebuffer_;}
private:
    void decodeGfx();
    u8 gfxPixel8(int code,int x,int y)const;
    u8 gfxPixel16(int code,int x,int y)const;
    static u32 rgbFromPaletteByte(u8 data);
    u32 tileColor(int color,int pen)const;
    bool spriteColor(u8 code,int pen,u32& out)const;
    void rotate270();

    std::vector<u8> gfx_;
    std::vector<u8> tile_pixels_;   // 256 chars * 8 * 8, predecoded 2bpp
    std::vector<u8> sprite_pixels_; // 128 sprites * 8 * 16, predecoded 2bpp
    std::array<u8,32> palette_ram_;
    std::array<u32,32> palette_rgb_;
    std::vector<u32> raster_;
    std::vector<u32> framebuffer_;
};
}
