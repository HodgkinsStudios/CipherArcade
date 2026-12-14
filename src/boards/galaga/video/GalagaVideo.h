#pragma once
#include "../core/Types.h"
#include <array>
#include <vector>
namespace board_galaga {
class GalagaVideo {
public:
    static const int NativeWidth = 224;
    static const int NativeHeight = 288;
    GalagaVideo();
    void reset();
    void setRoms(const std::vector<u8>& chars, const std::vector<u8>& sprites,
                 const std::vector<u8>& palette, const std::vector<u8>& charLookup,
                 const std::vector<u8>& spriteLookup);
    void render(const std::array<u8,0x800>& vram, const std::array<u8,0x400>& ram1,
                const std::array<u8,0x400>& ram2, const std::array<u8,0x400>& ram3,
                const std::array<u8,8>& latch);
    void advanceStars(const std::array<u8,8>& latch);
    bool graphicsDecodeValid() const { return graphicsDecodeValid_; }
    const std::vector<u32>& framebuffer() const { return framebuffer_; }
private:
    std::vector<u8> chars_, sprites_, charLookup_, spriteLookup_;
    // Predecoded exact Galaga 2-bpp graphics. Keeping the ROM-layout decode in
    // one place both avoids per-pixel bit-address work and makes the MAME-style
    // MSB-first bit numbering explicit.
    std::array<u8,256*8*8> decodedChars_{};
    std::array<u8,128*16*16> decodedSprites_{};
    std::array<u32,32> palette_{};
    std::array<u32,64> starPalette_{};
    // PROM lookup results collapsed once at ROM load. 0xFFFFFFFF is a
    // transparent pen sentinel; valid RGB output is always <= 0x00FFFFFF.
    std::array<u32,64*4> charPenColor_{};
    std::array<u32,64*4> spritePenColor_{};
    u16 starLfsr_ = 0x7fff;
    int starPreCycles_ = 22 * 256;
    int starPostCycles_ = 10 * 256;
    u8 starSetA_ = 0;
    u8 starSetB_ = 2;
    bool starEnabled_ = false;
    bool graphicsDecodeValid_ = false;
    std::vector<u32> raw_, framebuffer_;
    void decodeGraphics();
    u8 charPen(int code,int x,int y) const;
    u8 spritePen(int code,int x,int y) const;
    void putRaw(int x,int y,u32 c);
    void drawSpriteTile(int code,int color,int x,int y,bool fx,bool fy);
    void rotateRaw();
};
}
