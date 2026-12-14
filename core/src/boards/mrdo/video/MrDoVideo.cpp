#include "MrDoVideo.h"
#include "../core/Timing.h"
#include <algorithm>

namespace board_mrdo {
namespace {

static int clamp8(int v) { return std::max(0, std::min(255, v)); }

static int paletteWeight(int nibble) {
    // Match MAME's current Mr. Do! palette math, including float arithmetic
    // and truncation when the computed component is assigned to int.
    const float R1 = 150.0f, R2 = 120.0f, R3 = 100.0f, R4 = 75.0f, pull = 220.0f;
    const float diode = 0.7f;
    float parConductance = 0.0f;
    if (nibble & 1) parConductance += 1.0f / R1;
    if (nibble & 2) parConductance += 1.0f / R2;
    if (nibble & 4) parConductance += 1.0f / R3;
    if (nibble & 8) parConductance += 1.0f / R4;
    if (parConductance == 0.0f) return 0;
    const float par = 1.0f / parConductance;
    const float pot = pull / (pull + par) - diode;

    const float fullConductance = 1.0f/R1 + 1.0f/R2 + 1.0f/R3 + 1.0f/R4;
    const float fullPar = 1.0f / fullConductance;
    const float fullPot = pull / (pull + fullPar) - diode;
    return clamp8(static_cast<int>(255.0f * pot / fullPot));
}

} // namespace

MrDoVideo::MrDoVideo()
    : framebuffer_(NativeWidth * NativeHeight, 0xff000000u),
      scroll_x_(0), scroll_y_(0), flip_screen_(false) {
    palette_.fill(0xff000000u);
    sprite_pen_colors_.fill(0xff000000u);
    fg_decoded_.fill(0);
    bg_decoded_.fill(0);
    sprite_decoded_.fill(0);
    fg_layer_.fill(0);
    bg_layer_.fill(0);
    markAllTilesDirty();
}

void MrDoVideo::reset() {
    scroll_x_ = 0;
    scroll_y_ = 0;
    flip_screen_ = false;
    fg_layer_.fill(0);
    bg_layer_.fill(0);
    markAllTilesDirty();
    std::fill(framebuffer_.begin(), framebuffer_.end(), 0xff000000u);
}

void MrDoVideo::setGraphicsROMs(const std::vector<u8>& fg, const std::vector<u8>& bg,
                                const std::vector<u8>& sprites) {
    fg_gfx_ = fg;
    bg_gfx_ = bg;
    sprite_gfx_ = sprites;
    decodeGraphics();
    markAllTilesDirty();
}

void MrDoVideo::setPROMs(const std::vector<u8>& paletteHigh, const std::vector<u8>& paletteLow,
                         const std::vector<u8>& spriteLookup) {
    prom_hi_ = paletteHigh;
    prom_lo_ = paletteLow;
    sprite_lookup_ = spriteLookup;
    rebuildPalette();
    markAllTilesDirty();
}

void MrDoVideo::markBgTileDirty(std::size_t vramOffset) {
    bg_dirty_[vramOffset & 0x3ffu] = 1;
}

void MrDoVideo::markFgTileDirty(std::size_t vramOffset) {
    fg_dirty_[vramOffset & 0x3ffu] = 1;
}

void MrDoVideo::markAllTilesDirty() {
    bg_dirty_.fill(1);
    fg_dirty_.fill(1);
}

void MrDoVideo::decodeGraphics() {
    fg_decoded_.fill(0);
    bg_decoded_.fill(0);
    sprite_decoded_.fill(0);

    const std::vector<u8>* chars[2] = { &fg_gfx_, &bg_gfx_ };
    std::array<u8,512 * 64>* decoded[2] = { &fg_decoded_, &bg_decoded_ };
    for (int set = 0; set < 2; ++set) {
        if (chars[set]->size() < 0x2000) continue;
        for (int code = 0; code < 512; ++code) {
            for (int y = 0; y < 8; ++y) {
                const std::size_t off = static_cast<std::size_t>(code * 8 + y) & 0x0fff;
                const u8 p0 = (*chars[set])[off];
                const u8 p1 = (*chars[set])[0x1000 + off];
                u8* row = &(*decoded[set])[static_cast<std::size_t>(code * 64 + y * 8)];
                for (int x = 0; x < 8; ++x)
                    row[x] = static_cast<u8>(((p1 >> x) & 1) | (((p0 >> x) & 1) << 1));
            }
        }
    }

    if (sprite_gfx_.size() >= 0x2000) {
        for (int code = 0; code < 128; ++code) {
            for (int y = 0; y < 16; ++y) {
                u8* row = &sprite_decoded_[static_cast<std::size_t>(code * 256 + y * 16)];
                for (int x = 0; x < 16; ++x) {
                    const std::size_t off = static_cast<std::size_t>(code * 64 + y * 4 + (x >> 2));
                    const u8 b = sprite_gfx_[off];
                    const int bit = x & 3;
                    row[x] = static_cast<u8>(((b >> (bit + 4)) & 1) | (((b >> bit) & 1) << 1));
                }
            }
        }
    }
}

void MrDoVideo::rebuildPalette() {
    palette_.fill(0xff000000u);
    if (prom_hi_.size() < 0x20 || prom_lo_.size() < 0x20) return;
    int weights[16];
    for (int i = 0; i < 16; ++i) weights[i] = paletteWeight(i);

    for (int i = 0; i < 256; ++i) {
        // MAME's combined PROM region places U2 (high resistor bits) at +0x00
        // and T2 (low resistor bits) at +0x20. Their address wiring differs.
        const int t2Address = ((i >> 3) & 0x1c) + (i & 0x03);
        const int u2Address = ((i >> 0) & 0x1c) + (i & 0x03);
        const u8 t2 = prom_lo_[t2Address & 0x1f];
        const u8 u2 = prom_hi_[u2Address & 0x1f];
        const int r = weights[((t2 >> 0) & 3) + (((u2 >> 0) & 3) << 2)];
        const int g = weights[((t2 >> 2) & 3) + (((u2 >> 2) & 3) << 2)];
        const int b = weights[((t2 >> 4) & 3) + (((u2 >> 4) & 3) << 2)];
        palette_[i] = 0xff000000u | (static_cast<u32>(r) << 16) |
                      (static_cast<u32>(g) << 8) | static_cast<u32>(b);
    }

    sprite_pen_colors_.fill(palette_[0]);
    if (sprite_lookup_.size() >= 0x20) {
        for (int pen = 0; pen < 64; ++pen) {
            u8 entry = sprite_lookup_[pen & 0x1f];
            entry = (pen & 0x20) ? static_cast<u8>(entry >> 4)
                                 : static_cast<u8>(entry & 0x0f);
            const u8 indirect = static_cast<u8>(entry + ((entry & 0x0c) << 3));
            sprite_pen_colors_[pen] = palette_[indirect];
        }
    }
}

u8 MrDoVideo::spritePixel(int code, int x, int y) const {
    code &= 0x7f; x &= 15; y &= 15;
    return sprite_decoded_[static_cast<std::size_t>(code * 256 + y * 16 + x)];
}

u32 MrDoVideo::tileColor(u8 color, u8 pixel) const {
    return palette_[((static_cast<unsigned>(color) & 0x3f) << 2) | (pixel & 3)];
}

u32 MrDoVideo::spriteColor(u8 color, u8 pixel) const {
    return sprite_pen_colors_[((static_cast<unsigned>(color) & 0x0f) << 2) | (pixel & 3)];
}

void MrDoVideo::refreshTile(const std::array<u8,0x800>& vram,
                            const std::array<u8,512 * 64>& decoded,
                            std::array<u32,256 * 256>& layer,
                            int tileIndex) {
    const u8 attr = vram[static_cast<std::size_t>(tileIndex)];
    const int code = vram[static_cast<std::size_t>(0x400 + tileIndex)] + ((attr & 0x80) << 1);
    const bool forceOpaque = (attr & 0x40) != 0;
    const int color = attr & 0x3f;
    const int baseX = (tileIndex & 31) * 8;
    const int baseY = (tileIndex >> 5) * 8;
    const u8* source = &decoded[static_cast<std::size_t>((code & 0x1ff) * 64)];

    for (int y = 0; y < 8; ++y) {
        u32* dst = &layer[static_cast<std::size_t>((baseY + y) * 256 + baseX)];
        const u8* src = source + y * 8;
        for (int x = 0; x < 8; ++x) {
            const u8 pixel = src[x];
            dst[x] = (pixel != 0 || forceOpaque) ? tileColor(static_cast<u8>(color), pixel) : 0u;
        }
    }
}

void MrDoVideo::refreshDirtyTiles(const std::array<u8,0x800>& bgvram,
                                  const std::array<u8,0x800>& fgvram) {
    for (int i = 0; i < 1024; ++i) {
        if (bg_dirty_[static_cast<std::size_t>(i)]) {
            refreshTile(bgvram, bg_decoded_, bg_layer_, i);
            bg_dirty_[static_cast<std::size_t>(i)] = 0;
        }
        if (fg_dirty_[static_cast<std::size_t>(i)]) {
            refreshTile(fgvram, fg_decoded_, fg_layer_, i);
            fg_dirty_[static_cast<std::size_t>(i)] = 0;
        }
    }
}

void MrDoVideo::renderFrame(const std::array<u8,0x800>& bgvram,
                            const std::array<u8,0x800>& fgvram,
                            const std::array<u8,0x100>& spriteram) {
    static const int W = MrDoTiming::RawVisibleWidth;
    static const int H = MrDoTiming::RawVisibleHeight;
    refreshDirtyTiles(bgvram, fgvram);

    // Compose board-space pixels and ROT270 them directly into the final
    // framebuffer. This removes a full 240x192 intermediate-buffer pass.
    for (int py = 0; py < H; ++py) {
        for (int px = 0; px < W; ++px) {
            int sx = px + MrDoTiming::VisibleXStart;
            int sy = py + MrDoTiming::VisibleYStart;
            if (flip_screen_) { sx = 255 - sx; sy = 255 - sy; }

            const int bx = (sx + scroll_x_) & 0xff;
            const int by = (sy + (flip_screen_ ? (256 - scroll_y_) : scroll_y_)) & 0xff;
            u32 c = bg_layer_[static_cast<std::size_t>(by * 256 + bx)];
            if ((c & 0xff000000u) == 0) c = 0xff000000u;

            const u32 fg = fg_layer_[static_cast<std::size_t>((sy & 0xff) * 256 + (sx & 0xff))];
            if ((fg & 0xff000000u) != 0) c = fg;

            const int outX = py;
            const int outY = W - 1 - px;
            framebuffer_[static_cast<std::size_t>(outY * NativeWidth + outX)] = c;
        }
    }

    // Hardware/MAME ordering: walk sprite RAM from the end down to zero.
    // Global flip affects the tilemaps on this board; MAME's Mr. Do! driver
    // intentionally does not apply the global flip flag to sprite drawing.
    for (int offs = 0xfc; offs >= 0; offs -= 4) {
        if (spriteram[offs + 1] == 0) continue;
        const int code = spriteram[offs];
        const u8 attr = spriteram[offs + 2];
        const int color = attr & 0x0f;
        const bool flipx = (attr & 0x10) != 0;
        const bool flipy = (attr & 0x20) != 0;
        const int x0 = spriteram[offs + 3];
        const int y0 = 256 - spriteram[offs + 1];

        for (int dy = 0; dy < 16; ++dy) {
            const int sy = y0 + dy - MrDoTiming::VisibleYStart;
            if (sy < 0 || sy >= H) continue;
            const int srcy = flipy ? 15 - dy : dy;
            for (int dx = 0; dx < 16; ++dx) {
                const int sx = x0 + dx - MrDoTiming::VisibleXStart;
                if (sx < 0 || sx >= W) continue;
                const int srcx = flipx ? 15 - dx : dx;
                const u8 p = spritePixel(code, srcx, srcy);
                if (p == 0) continue;

                const int outX = sy;
                const int outY = W - 1 - sx;
                framebuffer_[static_cast<std::size_t>(outY * NativeWidth + outX)] =
                    spriteColor(static_cast<u8>(color), p);
            }
        }
    }
}

} // namespace board_mrdo
