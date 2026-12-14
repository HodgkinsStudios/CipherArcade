#pragma once

#include "../core/Types.h"
#include <array>
#include <vector>

namespace board_jrpacman {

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
    bool background_priority;
    bool char_bank;
    bool sprite_bank;
    u8 scroll;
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
    void setPaletteBank(bool value) { palette_bank_ = value; dirty_ = true; }
    void setColorTableBank(bool value) { colortable_bank_ = value; dirty_ = true; }
    void setBackgroundPriority(bool value) { background_priority_ = value; dirty_ = true; }
    void setCharBank(bool value) { char_bank_ = value; dirty_ = true; }
    void setSpriteBank(bool value) { sprite_bank_ = value; dirty_ = true; }
    void setScroll(u8 value) { scroll_ = value; dirty_ = true; }

    bool flipScreen() const { return flip_screen_; }
    bool paletteBank() const { return palette_bank_; }
    bool colorTableBank() const { return colortable_bank_; }
    bool backgroundPriority() const { return background_priority_; }
    bool charBank() const { return char_bank_; }
    bool spriteBank() const { return sprite_bank_; }
    u8 scroll() const { return scroll_; }

    void markDirty() { dirty_ = true; }
    bool dirty() const { return dirty_; }

    // Jr. Pac-Man's 0x800-byte video RAM is retained as the original project's
    // two 0x400 arrays.  Together they are a single address-linear block.
    void renderScanline(int rawY,
                        const std::array<u8, 0x400>& videoRamLo,
                        const std::array<u8, 0x400>& videoRamHi,
                        const std::array<u8, 0x10>& spriteRam,
                        const std::array<u8, 0x10>& spriteCoords);
    void finishFrame();

    void render(const std::array<u8, 0x400>& videoRamLo,
                const std::array<u8, 0x400>& videoRamHi,
                const std::array<u8, 0x10>& spriteRam,
                const std::array<u8, 0x10>& spriteCoords);

    const std::vector<u32>& framebuffer() const { return framebuffer_; }
    const std::vector<u32>& rawFramebuffer() const { return raw_framebuffer_; }
    const std::array<SpriteState, 8>& spriteStates() const { return sprites_; }
    const std::array<u32, 32>& indirectPalette() const { return indirect_palette_; }
    // Read-only decoded graphics views used by the hardware/reference audit.
    // They expose no mutable emulation state and add zero runtime work.
    const std::array<u8, 512 * 8 * 8>& decodedCharsForInspection() const { return decoded_chars_; }
    const std::array<u8, 128 * 16 * 16>& decodedSpritesForInspection() const { return decoded_sprites_; }

    PacmanVideoStateSnapshot captureState() const;
    bool restoreState(const PacmanVideoStateSnapshot& state);

private:
    static int tileIndexFor(int col, int row);
    static u8 videoByte(int index, const std::array<u8,0x400>& lo,
                        const std::array<u8,0x400>& hi);
    u8 charPixel(unsigned code, int x, int y) const;
    u8 spritePixel(unsigned code, int x, int y) const;
    void rebuildPalette();
    void rebuildDecodedGraphics();
    void rebuildColorLUT();
    void drawBackgroundScanline(int rawY,
                                const std::array<u8,0x400>& lo,
                                const std::array<u8,0x400>& hi,
                                bool transparent);
    void drawSpriteScanline(int slot, int rawY,
                            const std::array<u8, 0x10>& spriteRam,
                            const std::array<u8, 0x10>& spriteCoords, bool firstGroup);
    void rotateRawToDisplay();

    bool flip_screen_;
    bool palette_bank_;
    bool colortable_bank_;
    bool background_priority_;
    bool char_bank_;
    bool sprite_bank_;
    u8 scroll_;
    bool dirty_;

    std::vector<u8> gfx_rom_;
    std::vector<u8> color_prom_;
    std::vector<u8> palette_prom_;
    std::vector<u32> raw_framebuffer_;
    std::vector<u32> framebuffer_;
    std::array<u32, 32> indirect_palette_;

    // Jr. Pac-Man doubles both tile and sprite code space using independent
    // banks selected by the second LS259 latch.
    std::array<u8, 512 * 8 * 8> decoded_chars_;
    std::array<u8, 128 * 16 * 16> decoded_sprites_;
    std::array<u32, 128 * 4> pen_colors_;
    std::array<u8, 128 * 4> pen_opaque_;
    // Predecoded Jr. Pac-Man tilemap wiring.  This removes the non-power-of-two
    // mapper/modulo arithmetic from the per-scanline hot path without changing
    // when video RAM is sampled.
    std::array<u16, 36 * 54> tile_index_lut_;
    std::array<u16, 36 * 54> color_index_lut_;
    std::array<SpriteState, 8> sprites_;
};

} // namespace board_jrpacman
