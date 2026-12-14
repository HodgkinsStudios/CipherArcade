#pragma once
#include "../core/Types.h"
#include <array>
#include <vector>

namespace board_tetris {

class TetrisVideo {
public:
    static constexpr int NativeWidth = 336;
    static constexpr int NativeHeight = 240;
    static constexpr int TileCount = 2048;

    TetrisVideo();
    void reset();
    void setTileROM(const std::vector<u8>& rom);
    void render(const std::array<u8,0x1000>& vram, const std::array<u8,0x100>& paletteRam);
    const std::vector<u32>& framebuffer() const { return framebuffer_; }

private:
    static u32 rgb332(u8 value);
    void drawTile(int tx, int ty, u16 code, u8 color);

    // Decode the 4bpp graphics once at ROM-install time.  The hardware stores
    // each 8x8 tile as 32 packed bytes; the renderer then consumes one byte
    // per pixel instead of unpacking nibbles on every frame.
    std::vector<u8> decoded_tiles_;
    std::vector<u32> framebuffer_;
    std::array<u8,0x1000> cached_vram_;
    std::array<u8,0x100> cached_palette_ram_;
    std::array<u32,0x100> palette_;
    bool cache_valid_;
};

} // namespace board_tetris
