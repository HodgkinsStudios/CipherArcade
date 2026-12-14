#pragma once

#include "../core/Types.h"
#include <array>
#include <vector>

namespace board_pengo {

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
    bool palette_bank;
    bool colortable_bank;
    bool gfx_bank;
    bool dirty;
    std::vector<u32> raw_framebuffer;
    std::vector<u32> framebuffer;
    std::array<u32, 32> indirect_palette;
    std::array<SpriteState, 8> sprites;
};

class PacmanVideo {
public:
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
    void setPaletteBank(bool bank) { palette_bank_ = bank; dirty_ = true; }
    void setColorTableBank(bool bank) { colortable_bank_ = bank; dirty_ = true; }
    void setGraphicsBank(bool bank) { gfx_bank_ = bank; dirty_ = true; }
    bool flipScreen() const { return flip_screen_; }
    bool paletteBank() const { return palette_bank_; }
    bool colorTableBank() const { return colortable_bank_; }
    bool graphicsBank() const { return gfx_bank_; }

    void markDirty() { dirty_ = true; }
    bool dirty() const { return dirty_; }

    void renderScanline(int rawY,
                        const std::array<u8, 0x400>& videoRam,
                        const std::array<u8, 0x400>& colorRam,
                        const std::array<u8, 0x10>& spriteRam,
                        const std::array<u8, 0x10>& spriteCoords);
    void finishFrame();
    void render(const std::array<u8, 0x400>& videoRam,
                const std::array<u8, 0x400>& colorRam,
                const std::array<u8, 0x10>& spriteRam,
                const std::array<u8, 0x10>& spriteCoords);

    const std::vector<u32>& framebuffer() const { return framebuffer_; }
    const std::vector<u32>& rawFramebuffer() const { return raw_framebuffer_; }
    const std::array<SpriteState, 8>& spriteStates() const { return sprites_; }
    const std::array<u32, 32>& indirectPalette() const { return indirect_palette_; }

    PacmanVideoStateSnapshot captureState() const;
    bool restoreState(const PacmanVideoStateSnapshot& state);

private:
    static int tileIndexFor(int col, int row);
    u8 charPixel(unsigned code, int x, int y) const;
    u8 spritePixel(unsigned code, int x, int y) const;
    u32 lookupColor(u8 color, u8 pixel) const;
    bool spritePixelTransparent(u8 color, u8 pixel) const;
    void rebuildPalette();
    void rebuildDecodedGraphics();
    void rebuildColorLUT();
    void putRawPixel(int x, int y, u32 argb);
    void drawTile(int col, int row, unsigned code, u8 color);
    void drawSprite(int slot, const std::array<u8, 0x10>& spriteRam,
                    const std::array<u8, 0x10>& spriteCoords);
    void drawSpriteScanline(int slot, int rawY,
                            const std::array<u8, 0x10>& spriteRam,
                            const std::array<u8, 0x10>& spriteCoords);
    void rotateRawToDisplay();

    bool flip_screen_;
    bool palette_bank_;
    bool colortable_bank_;
    bool gfx_bank_;
    bool dirty_;
    std::vector<u8> gfx_rom_;
    std::vector<u8> color_prom_;
    std::vector<u8> palette_prom_;
    std::vector<u32> raw_framebuffer_;
    std::vector<u32> framebuffer_;
    std::array<u32, 32> indirect_palette_;
    std::array<u8, 512 * 8 * 8> decoded_chars_;
    std::array<u8, 128 * 16 * 16> decoded_sprites_;
    std::array<u32, 128 * 4> pen_colors_;
    std::array<u8, 128 * 4> pen_opaque_;
    std::array<SpriteState, 8> sprites_;
};

} // namespace board_pengo
