#pragma once
#include "../core/Types.h"
#include <array>
#include <vector>

namespace board_pacland {

class PaclandVideo {
public:
    static const int NativeWidth = 288;
    static const int NativeHeight = 224;

    PaclandVideo();
    void reset();
    void setROMs(const std::vector<u8>& fg, const std::vector<u8>& bg,
                 const std::vector<u8>& sprites, const std::vector<u8>& proms);
    void setScroll(int layer, u16 value) { scroll_[layer&1]=value&0x1ff; }
    void setPaletteBank(u8 b) { palette_bank_=b&3; }
    void setFlip(bool f) { flip_=f; }
    bool flip() const { return flip_; }

    void render(const std::array<u8,0x1000>& fgRam,
                const std::array<u8,0x1000>& bgRam,
                const std::array<u8,0x1800>& spriteRam);
    const std::vector<u32>& framebuffer() const { return framebuffer_; }

private:
    void decodeGraphics();
    void rebuildPalette();
    u8 charPixel(bool fg, unsigned code, int x, int y) const;
    u8 spritePixel(unsigned code, int x, int y) const;
    u8 tileLookup(bool fg, unsigned color, u8 pen) const;
    u8 spriteLookup(unsigned color, u8 pen) const;
    u32 rgbFor(u8 indirect) const;
    bool tileAt(bool fg, int screenX, int screenY,
                const std::array<u8,0x1000>& ram,
                u8& indirect, bool& priority) const;

    std::vector<u8> fg_rom_, bg_rom_, sprite_rom_, proms_;
    std::vector<u8> fg_dec_, bg_dec_, sprite_dec_;
    std::array<std::array<u32,256>,4> rgb_banks_;
    std::array<u8,0x400> fg_lut_, bg_lut_, sprite_lut_;
    std::vector<u32> framebuffer_;
    // Frame scratch is persistent to keep the 60.606 Hz render path allocation-free.
    std::vector<s16> sprite_normal_, sprite_top_;
    std::vector<u8> sprite_high_;
    u16 scroll_[2];
    u8 palette_bank_;
    bool flip_;
};

} // namespace board_pacland
