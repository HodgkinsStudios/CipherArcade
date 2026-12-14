#pragma once

#include "../core/Types.h"
#include <array>
#include <vector>

namespace pacplus_core {

struct SpriteState {
    u8 code;
    u8 color;
    int x;
    int y;
    bool flip_x;
    bool flip_y;
};

struct PacmanVideoStateSnapshot {
    bool flip_screen;
    bool dirty;
    std::vector<u32> raw_framebuffer;
    std::vector<u32> framebuffer;
    std::array<u32, 32> indirect_palette;
    std::array<SpriteState, 8> sprites;
};

class PacmanVideo {
public:
    // Physical monitor orientation after the original ROT90 cabinet transform.
    static const int NativeWidth = 224;
    static const int NativeHeight = 288;
    static const int RawWidth = 288;
    static const int RawHeight = 224;

    PacmanVideo();
    void reset();

    void setGraphicsROM(const std::vector<u8>& charsAndSprites);
    void setColorPROM(const std::vector<u8>& prom);
    void setPalettePROM(const std::vector<u8>& prom);

    void setFlipScreen(bool flip) { flip_screen_ = flip; dirty_ = true; }
    bool flipScreen() const { return flip_screen_; }

    void markDirty() { dirty_ = true; }
    bool dirty() const { return dirty_; }

    // Raster path: the scheduler snapshots one visible scanline at its hardware
    // scanline boundary. finishFrame() rotates the completed 288x224 board
    // raster to the cabinet's 224x288 monitor orientation.
    void renderScanline(int rawY,
                        const std::array<u8, 0x400>& videoRam,
                        const std::array<u8, 0x400>& colorRam,
                        const std::array<u8, 0x10>& spriteRam,
                        const std::array<u8, 0x10>& spriteCoords);
    void finishFrame();

    // Convenience full-frame render used by isolated tests/tools.
    void render(const std::array<u8, 0x400>& videoRam,
                const std::array<u8, 0x400>& colorRam,
                const std::array<u8, 0x10>& spriteRam,
                const std::array<u8, 0x10>& spriteCoords);

    const std::vector<u32>& framebuffer() const { return framebuffer_; }
    const std::vector<u32>& rawFramebuffer() const { return raw_framebuffer_; }
    const std::array<SpriteState, 8>& spriteStates() const { return sprites_; }
    const std::array<u32, 32>& indirectPalette() const { return indirect_palette_; }

    // Read-only decoded ROM/PROM inspection. These are useful for regression
    // tests and research tools and do not expose mutable emulated state.
    u8 decodedCharacterPixel(u8 code, int x, int y) const { return charPixel(code, x, y); }
    u8 decodedSpritePixel(u8 code, int x, int y) const { return spritePixel(code, x, y); }
    u32 decodedPenColor(u8 color, u8 pixel) const { return lookupColor(color, pixel); }
    bool decodedPenOpaque(u8 color, u8 pixel) const { return !spritePixelTransparent(color, pixel); }

    PacmanVideoStateSnapshot captureState() const;
    bool restoreState(const PacmanVideoStateSnapshot& state);

private:
    static int tileIndexFor(int col, int row);
    u8 charPixel(u8 code, int x, int y) const;
    u8 spritePixel(u8 code, int x, int y) const;
    u32 lookupColor(u8 color, u8 pixel) const;
    bool spritePixelTransparent(u8 color, u8 pixel) const;
    void rebuildPalette();
    void rebuildDecodedGraphics();
    void rebuildColorLUT();
    void putRawPixel(int x, int y, u32 argb);
    void drawTile(int col, int row, u8 code, u8 color);
    void drawSprite(int slot, const std::array<u8, 0x10>& spriteRam,
                    const std::array<u8, 0x10>& spriteCoords, bool firstGroup);
    void drawSpriteScanline(int slot, int rawY,
                            const std::array<u8, 0x10>& spriteRam,
                            const std::array<u8, 0x10>& spriteCoords, bool firstGroup);
    void rotateRawToDisplay();

    bool flip_screen_;
    bool dirty_;
    std::vector<u8> gfx_rom_;
    std::vector<u8> color_prom_;
    std::vector<u8> palette_prom_;
    std::vector<u32> raw_framebuffer_;
    std::vector<u32> framebuffer_;
    std::array<u32, 32> indirect_palette_;
    // ROM/PROM-derived caches. They contain no mutable emulated state and are
    // rebuilt whenever their source ROM/PROM changes. Decoding graphics bits
    // and resistor/lookup PROMs once turns the 60 Hz raster path into simple
    // indexed loads without changing when RAM is sampled.
    std::array<u8, 256 * 8 * 8> decoded_chars_;
    std::array<u8, 64 * 16 * 16> decoded_sprites_;
    std::array<u32, 32 * 4> pen_colors_;
    std::array<u8, 32 * 4> pen_opaque_;
    std::array<SpriteState, 8> sprites_;
};

} // namespace pacplus_core
