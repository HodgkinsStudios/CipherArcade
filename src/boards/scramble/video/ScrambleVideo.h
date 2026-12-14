#pragma once
#include "../core/Types.h"
#include <array>
#include <vector>

namespace board_scramble {
class ScrambleVideo {
public:
    // Scramble hardware draws a 256x224 visible raster which the cabinet
    // monitor presents rotated 90 degrees clockwise (MAME ROT90): 224x256.
    static const int NativeWidth=224;
    static const int NativeHeight=256;
    ScrambleVideo();
    void reset();
    void setROM(const std::array<u8,0x1000>& gfx,const std::array<u8,0x20>& prom);
    void render(const std::array<u8,0x400>& video,const std::array<u8,0x40>& attr,
                const std::array<u8,0x20>& sprites,const std::array<u8,0x20>& bullets,
                bool flipX,bool flipY,bool starsEnable,bool backgroundEnable,u64 frame);
    const std::vector<u32>& framebuffer() const { return framebuffer_; }
private:
    struct Star{u16 x;u8 y,c;};
    void rebuildPalette();
    void rebuildStars();
    void rebuildDecodedGfx();
    void put(int x,int rawY,u32 c);
    void rotateToDisplay();
    std::array<u8,0x1000> gfx_;
    std::array<u8,0x20> prom_;
    std::array<u32,32> palette_;
    std::array<u32,64> starPalette_;
    std::array<u8,256*64> charPixels_;
    std::array<u8,64*256> spritePixels_;
    std::vector<Star> stars_;
    std::vector<u32> rawFramebuffer_;
    std::vector<u32> framebuffer_;
};
} // namespace board_scramble
