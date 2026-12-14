#pragma once
#include "../core/Types.h"
#include <array>
#include <vector>

namespace board_frogger {

class FroggerVideo {
public:
    // Galaxian-derived board: 256x224 visible raster, cabinet monitor ROT90.
    static const int RawWidth = 256;
    static const int RawHeight = 224;
    static const int NativeWidth = 224;
    static const int NativeHeight = 256;

    FroggerVideo();
    void reset();
    void setGraphicsROM(const std::vector<u8>& data);
    void setColorPROM(const std::vector<u8>& data);
    void render(const std::array<u8,0x400>& videoRam,
                const std::array<u8,0x100>& objectRam,
                bool flipX, bool flipY);

    const std::vector<u32>& framebuffer() const { return framebuffer_; }
    const std::vector<u32>& rawFramebuffer() const { return raw_framebuffer_; }

private:
    static u8 nibbleSwap(u8 v) { return static_cast<u8>((v >> 4) | (v << 4)); }
    static u8 froggerColor(u8 c) { return static_cast<u8>(((c >> 1) & 0x03) | ((c << 2) & 0x04)); }
    void decodeGraphics();
    void rebuildPalette();
    u8 charPixel(u8 code, int x, int y) const;
    u8 spritePixel(u8 code, int x, int y) const;
    void drawSprites(const std::array<u8,0x100>& objectRam, bool flipX, bool flipY);
    void rotateRawToDisplay();

    std::vector<u8> gfx_rom_;
    std::vector<u8> prom_;
    std::array<u8,256*8*8> decoded_chars_;
    std::array<u8,64*16*16> decoded_sprites_;
    std::array<u32,32> palette_;
    std::vector<u32> raw_framebuffer_;
    std::vector<u32> framebuffer_;
};

} // namespace board_frogger
