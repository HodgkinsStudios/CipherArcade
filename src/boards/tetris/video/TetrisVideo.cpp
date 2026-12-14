#include "TetrisVideo.h"
#include <algorithm>

namespace board_tetris {

namespace {
inline u8 expand3(u8 v) {
    // Exact 3-bit-to-8-bit bit replication (abc -> abcabcab).
    v &= 7u;
    return static_cast<u8>((v << 5) | (v << 2) | (v >> 1));
}
inline u8 expand2(u8 v) {
    // Exact 2-bit-to-8-bit bit replication (ab -> abababab).
    v &= 3u;
    return static_cast<u8>((v << 6) | (v << 4) | (v << 2) | v);
}
}

TetrisVideo::TetrisVideo()
    : decoded_tiles_(),
      framebuffer_(NativeWidth * NativeHeight, 0xff000000u),
      cached_vram_(),
      cached_palette_ram_(),
      palette_(),
      cache_valid_(false) {
    cached_vram_.fill(0);
    cached_palette_ram_.fill(0);
    palette_.fill(0xff000000u);
}

void TetrisVideo::reset() {
    std::fill(framebuffer_.begin(), framebuffer_.end(), 0xff000000u);
    cache_valid_ = false;
}

void TetrisVideo::setTileROM(const std::vector<u8>& rom) {
    decoded_tiles_.clear();
    cache_valid_ = false;
    if (rom.size() < 0x10000u) return;

    decoded_tiles_.resize(static_cast<std::size_t>(TileCount) * 64u);
    for (int code = 0; code < TileCount; ++code) {
        const std::size_t packedBase = static_cast<std::size_t>(code) * 32u;
        const std::size_t decodedBase = static_cast<std::size_t>(code) * 64u;
        for (int py = 0; py < 8; ++py) {
            const u8* src = &rom[packedBase + static_cast<std::size_t>(py) * 4u];
            u8* dst = &decoded_tiles_[decodedBase + static_cast<std::size_t>(py) * 8u];
            for (int pair = 0; pair < 4; ++pair) {
                const u8 packed = src[pair];
                dst[pair * 2 + 0] = static_cast<u8>(packed >> 4);
                dst[pair * 2 + 1] = static_cast<u8>(packed & 0x0f);
            }
        }
    }
}

u32 TetrisVideo::rgb332(u8 v) {
    const u32 r = expand3(static_cast<u8>(v >> 5));
    const u32 g = expand3(static_cast<u8>(v >> 2));
    const u32 b = expand2(v);
    return 0xff000000u | (r << 16) | (g << 8) | b;
}

void TetrisVideo::drawTile(int tx, int ty, u16 code, u8 color) {
    if (code >= TileCount || decoded_tiles_.size() < static_cast<std::size_t>(TileCount) * 64u) return;
    const std::size_t srcBase = static_cast<std::size_t>(code) * 64u;
    const unsigned palBase = static_cast<unsigned>(color & 0x0f) << 4;
    for (int py = 0; py < 8; ++py) {
        u32* dst = &framebuffer_[static_cast<std::size_t>((ty * 8 + py) * NativeWidth + tx * 8)];
        const u8* src = &decoded_tiles_[srcBase + static_cast<std::size_t>(py) * 8u];
        for (int px = 0; px < 8; ++px) dst[px] = palette_[palBase + src[px]];
    }
}

void TetrisVideo::render(const std::array<u8,0x1000>& vram,
                         const std::array<u8,0x100>& paletteRam) {
    if (decoded_tiles_.size() < static_cast<std::size_t>(TileCount) * 64u) {
        reset();
        return;
    }

    bool paletteChanged = !cache_valid_;
    if (!paletteChanged) {
        paletteChanged = !std::equal(paletteRam.begin(), paletteRam.end(), cached_palette_ram_.begin());
    }
    if (paletteChanged) {
        for (std::size_t i = 0; i < palette_.size(); ++i) palette_[i] = rgb332(paletteRam[i]);
        cached_palette_ram_ = paletteRam;
    }

    // Hardware tilemap is 64x32; the raw screen exposes the leftmost 42
    // columns and first 30 rows.  Match MAME's dirty-tile behavior: redraw
    // only visible entries whose 2-byte descriptor changed, except when a
    // palette write invalidates all visible pixels.
    for (int ty = 0; ty < 30; ++ty) {
        for (int tx = 0; tx < 42; ++tx) {
            const int tileIndex = ty * 64 + tx;
            const std::size_t off = static_cast<std::size_t>(tileIndex * 2);
            const u8 lo = vram[off];
            const u8 hi = vram[off + 1];
            if (!paletteChanged && cache_valid_ && cached_vram_[off] == lo && cached_vram_[off + 1] == hi) continue;

            cached_vram_[off] = lo;
            cached_vram_[off + 1] = hi;
            const u16 code = static_cast<u16>(lo | ((hi & 0x07u) << 8));
            const u8 color = static_cast<u8>((hi >> 4) & 0x0f);
            drawTile(tx, ty, code, color);
        }
    }
    cache_valid_ = true;
}

} // namespace board_tetris
