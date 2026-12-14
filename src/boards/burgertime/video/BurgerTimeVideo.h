#pragma once
// Created by Jacob Hodgkins
#include "../core/Types.h"
#include <array>
#include <vector>

namespace board_burgertime {

class BurgerTimeVideo {
public:
    static constexpr int NativeWidth = 240;
    static constexpr int NativeHeight = 240;

    BurgerTimeVideo();
    void reset();
    void prepareGraphics(const std::vector<u8>& gfx1, const std::vector<u8>& gfx2);
    void render(const std::array<u8,0x400>& videoRam,
                const std::array<u8,0x400>& colorRam,
                const std::array<u8,16>& paletteRam,
                u8 scroll0, bool flip,
                const std::vector<u8>& bgMap);
    const std::vector<u32>& framebuffer() const { return framebuffer_; }

    // Exposed for deterministic palette validation.
    static u32 decodePaletteByte(u8 encoded);

private:
    std::vector<u32> framebuffer_;
    std::array<u8,256*256> raw_{};
    std::array<u32,16> palette_{};
    std::array<u8,16> paletteSource_{};
    bool paletteValid_ = false;

    // ROM graphics are immutable, so decode each character/sprite/background
    // tile once when the embedded set loads. This replaces millions of bitplane
    // lookups per second with compact indexed-pixel reads.
    std::vector<u8> decodedChars_;   // 1024 * 8 * 8
    std::vector<u8> decodedSprites_; // 256  * 16 * 16
    std::vector<u8> decodedBg_;      // 64   * 16 * 16
    int spriteCount_ = 0;
    int bgCount_ = 0;

    void rebuildPaletteIfChanged(const std::array<u8,16>& p);
    static void decode8x8Chars(const std::vector<u8>& src, std::vector<u8>& dst);
    static int decode16x16(const std::vector<u8>& src, std::vector<u8>& dst);
    void plot16(const std::vector<u8>& decoded, int count, int code, int basePen,
                int x, int y, bool fx, bool fy, bool transparent);
    void drawSprites(const std::array<u8,0x400>& vr, bool flip);
    void drawBackground(const std::vector<u8>& map, u8 scroll0, bool flip);
};

} // namespace board_burgertime
