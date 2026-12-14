#pragma once
#include "../core/Types.h"
#include <array>
#include <cstddef>
#include <vector>

namespace board_mrdo {

class MrDoVideo {
public:
    static const int NativeWidth = 192;
    static const int NativeHeight = 240;

    MrDoVideo();
    void reset();
    void setGraphicsROMs(const std::vector<u8>& fg, const std::vector<u8>& bg,
                         const std::vector<u8>& sprites);
    void setPROMs(const std::vector<u8>& paletteHigh, const std::vector<u8>& paletteLow,
                  const std::vector<u8>& spriteLookup);
    void setFlipScreen(bool flip) { flip_screen_ = flip; }
    bool flipScreen() const { return flip_screen_; }
    void setScrollX(u8 v) { scroll_x_ = v; }
    void setScrollY(u8 v) { scroll_y_ = v; }
    u8 scrollX() const { return scroll_x_; }
    u8 scrollY() const { return scroll_y_; }

    // Mr. Do! uses conventional 32x32 tilemaps. Cache the decoded/colorized
    // tile pixels and invalidate only the tile touched by a VRAM write. This
    // mirrors the dirty-tile approach used by mature arcade emulators and
    // keeps rendering inexpensive without changing a single visible pixel.
    void markBgTileDirty(std::size_t vramOffset);
    void markFgTileDirty(std::size_t vramOffset);
    void markAllTilesDirty();

    void renderFrame(const std::array<u8,0x800>& bgvram,
                     const std::array<u8,0x800>& fgvram,
                     const std::array<u8,0x100>& spriteram);
    const std::vector<u32>& framebuffer() const { return framebuffer_; }

private:
    u8 spritePixel(int code, int x, int y) const;
    u32 tileColor(u8 color, u8 pixel) const;
    u32 spriteColor(u8 color, u8 pixel) const;
    void rebuildPalette();
    void decodeGraphics();
    void refreshDirtyTiles(const std::array<u8,0x800>& bgvram,
                           const std::array<u8,0x800>& fgvram);
    void refreshTile(const std::array<u8,0x800>& vram,
                     const std::array<u8,512 * 64>& decoded,
                     std::array<u32,256 * 256>& layer,
                     int tileIndex);

    std::vector<u8> fg_gfx_;
    std::vector<u8> bg_gfx_;
    std::vector<u8> sprite_gfx_;
    std::vector<u8> prom_hi_;
    std::vector<u8> prom_lo_;
    std::vector<u8> sprite_lookup_;
    std::array<u32,256> palette_;
    std::array<u32,64> sprite_pen_colors_;
    std::array<u8,512 * 64> fg_decoded_;
    std::array<u8,512 * 64> bg_decoded_;
    std::array<u8,128 * 256> sprite_decoded_;

    // A zero alpha byte means transparent; all real palette entries are
    // stored as opaque ARGB. The caches are board-space 256x256 tilemaps.
    std::array<u32,256 * 256> fg_layer_;
    std::array<u32,256 * 256> bg_layer_;
    std::array<u8,1024> fg_dirty_;
    std::array<u8,1024> bg_dirty_;

    std::vector<u32> framebuffer_;
    u8 scroll_x_;
    u8 scroll_y_;
    bool flip_screen_;
};

} // namespace board_mrdo
