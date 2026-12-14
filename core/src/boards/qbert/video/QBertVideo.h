#pragma once

// Created by Jacob Hodgkins

#include "../core/Types.h"
#include <array>
#include <vector>

namespace board_qbert {

class QBertVideo {
public:
    static const int HardwareWidth = 256;
    static const int HardwareHeight = 240;
    static const int NativeWidth = 240;
    static const int NativeHeight = 256;

    QBertVideo();
    void reset();
    void setBackgroundROM(const std::array<u8,0x2000>& rom);
    void setSpriteROM(const std::array<u8,0x8000>& rom);
    void paletteWrite(unsigned offset, u8 data);
    void setOutput(u8 data);
    void render(const std::array<u8,0x400>& videoram, const std::array<u8,0x100>& spriteram);
    const std::vector<u32>& framebuffer() const { return framebuffer_; }
    bool backgroundPriority() const { return (output_ & 1) != 0; }

    // Deterministic validation helpers used by --video-selftest.
    u32 paletteEntry(unsigned index) const { return palette_[index & 15u]; }
    u8 decodedBackgroundPixel(unsigned code,unsigned x,unsigned y) const {
        return decoded_bg_[(code & 255u)*64u+(y & 7u)*8u+(x & 7u)];
    }
    u8 decodedSpritePixel(unsigned code,unsigned x,unsigned y) const {
        return decoded_sprites_[(code & 255u)*256u+(y & 15u)*16u+(x & 15u)];
    }

private:
    void decodeBackground();
    void decodeSprites();
    void drawBackground(const std::array<u8,0x400>& vram,bool transparent);
    void drawSprites(const std::array<u8,0x100>& spr);
    u32 color(unsigned pen) const { return palette_[pen & 15]; }
    void updatePalette(unsigned index);

    std::array<u8,0x2000> bg_;
    std::array<u8,0x8000> sprites_;
    // Immutable ROM graphics are decoded once. This removes all bitplane/nibble
    // work from the per-frame hot path without changing a single source pixel.
    std::array<u8,256*8*8> decoded_bg_;
    std::array<u8,256*16*16> decoded_sprites_;
    std::array<u8,HardwareWidth*HardwareHeight> pens_;
    std::array<u8,0x20> palram_;
    std::array<u32,16> palette_;
    std::vector<u32> framebuffer_;
    u8 output_;
};

} // namespace board_qbert
