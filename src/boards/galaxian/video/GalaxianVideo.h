// Created by Jacob Hodgkins.
#pragma once
#include "../core/Types.h"
#include <array>
#include <vector>

namespace board_galaxian {

class GalaxianVideo {
public:
    // Galaxian's 6.144 MHz logical video is expanded 3x horizontally so the
    // two asymmetric star-RNG clocks per pixel can be represented exactly,
    // matching the preservation-oriented MAME model.
    static const int LogicalRawWidth = 256;
    static const int RawHeight = 224;
    static const int HorizontalScale = 3;
    static const int RawWidth = LogicalRawWidth * HorizontalScale; // 768 master-clock pixels

    // Cabinet presentation is ROT90. The frontend keeps the same visible
    // 224x256 aspect while presenting this 224x768 subpixel framebuffer with
    // a 3:1 source-pixel aspect ratio.
    static const int NativeWidth = 224;
    static const int NativeHeight = 256;
    static const int FramebufferWidth = NativeWidth;
    static const int FramebufferHeight = NativeHeight * HorizontalScale;
    static const int StarPeriod = 131071;

    GalaxianVideo();
    void reset();
    void setGraphicsROM(const std::vector<u8>& data);
    void setColorPROM(const std::vector<u8>& data);
    void setFlipX(bool value) { flip_x_ = value; }
    void setFlipY(bool value) { flip_y_ = value; }
    void setStarsEnabled(bool enabled, int rasterY, int rasterMasterX);

    // Draw exactly once for a physical scanline. This supports MAME-style
    // partial-update semantics: a mid-scanline VRAM/object/latch write first
    // freezes the current line with the old state, then changes state for the
    // next line.
    void renderScanlineOnce(int physicalY,
                            const std::array<u8,0x400>& videoRam,
                            const std::array<u8,0x100>& objectRam);
    void finishFrame();

    const std::vector<u32>& framebuffer() const { return framebuffer_; }
    const std::array<u32,32>& mainPalette() const { return palette_; }
    const std::array<u32,64>& starPalette() const { return star_palette_; }

private:
    static u32 argb(u8 r, u8 g, u8 b);
    static u8 bitAt(const std::vector<u8>& data, std::size_t baseByte, int bitOffset);
    void rebuildPalette();
    void rebuildStars();
    void rebuildGraphicsCache();
    void renderScanline(int physicalY,
                        const std::array<u8,0x400>& videoRam,
                        const std::array<u8,0x100>& objectRam);
    void rotateRawToDisplay();
    void drawStarsOnLine(int physicalY, std::array<u32,RawWidth>& line) const;
    void drawSpritesOnLine(int physicalY, std::array<u32,RawWidth>& line,
                           const std::array<u8,0x100>& objectRam) const;
    void drawBulletsOnLine(int physicalY, std::array<u32,RawWidth>& line,
                           const std::array<u8,0x100>& objectRam) const;

    std::vector<u8> gfx_;
    std::vector<u8> prom_;
    std::array<u8,256*64> char_pixels_;
    std::array<u8,64*256> sprite_pixels_;
    std::array<u32,32> palette_;
    std::array<u32,64> star_palette_;
    std::array<u8,StarPeriod> stars_;
    bool flip_x_;
    bool flip_y_;
    bool stars_enabled_;
    int star_origin_;
    int last_rendered_scanline_;
    std::vector<u32> raw_framebuffer_;
    std::vector<u32> framebuffer_;
};

} // namespace board_galaxian
