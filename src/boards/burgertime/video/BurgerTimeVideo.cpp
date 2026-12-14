#include "BurgerTimeVideo.h"
#include <algorithm>

namespace board_burgertime {

BurgerTimeVideo::BurgerTimeVideo()
    : framebuffer_(NativeWidth * NativeHeight, 0xff000000u) {
    reset();
}

void BurgerTimeVideo::reset() {
    raw_.fill(0);
    palette_.fill(0xff000000u);
    paletteSource_.fill(0);
    paletteValid_ = false;
    std::fill(framebuffer_.begin(), framebuffer_.end(), 0xff000000u);
}

namespace {

constexpr u8 expand3To8(u8 v) {
    v &= 0x07;
    return static_cast<u8>((v << 5) | (v << 2) | (v >> 1));
}

constexpr u8 expand2To8(u8 v) {
    v &= 0x03;
    return static_cast<u8>((v << 6) | (v << 4) | (v << 2) | v);
}

} // namespace

u32 BurgerTimeVideo::decodePaletteByte(u8 encoded) {
    // BurgerTime's writable palette RAM is the reference driver's
    // BGR_233_inverted format.  Invert the byte first, then expand its
    // 3/3/2-bit RGB fields by digital bit replication (palexpand semantics).
    const u8 d = static_cast<u8>(~encoded);
    const u8 r = expand3To8(static_cast<u8>(d >> 0));
    const u8 g = expand3To8(static_cast<u8>(d >> 3));
    const u8 b = expand2To8(static_cast<u8>(d >> 6));

    return 0xff000000u | (static_cast<u32>(r) << 16) |
           (static_cast<u32>(g) << 8) | static_cast<u32>(b);
}

void BurgerTimeVideo::rebuildPaletteIfChanged(const std::array<u8,16>& p) {
    for (int i = 0; i < 16; ++i) {
        if (!paletteValid_ || paletteSource_[i] != p[i]) {
            paletteSource_[i] = p[i];
            palette_[i] = decodePaletteByte(p[i]);
        }
    }
    paletteValid_ = true;
}

void BurgerTimeVideo::decode8x8Chars(const std::vector<u8>& src, std::vector<u8>& dst) {
    dst.assign(1024u * 64u, 0);
    if (src.size() < 0x6000) return;
    for (int code = 0; code < 1024; ++code) {
        u8* out = &dst[static_cast<std::size_t>(code) * 64u];
        for (int y = 0; y < 8; ++y) {
            for (int x = 0; x < 8; ++x) {
                u8 px = 0;
                const int bit = 7 - x;
                for (int p = 0; p < 3; ++p) {
                    // MAME's gfx decoder assigns planeoffset[0] to the MSB.
                    // gfx_8x8x3_planar lists planes as 2/3, 1/3, 0/3, so
                    // their pixel weights are 4, 2, 1 respectively.
                    const int po = (2 - p) * 0x2000;
                    const u8 planeBit = static_cast<u8>(1u << (2 - p));
                    if ((src[po + code * 8 + y] >> bit) & 1)
                        px |= planeBit;
                }
                out[y * 8 + x] = px;
            }
        }
    }
}

int BurgerTimeVideo::decode16x16(const std::vector<u8>& src, std::vector<u8>& dst) {
    if (src.empty() || src.size() % 3 != 0) {
        dst.clear();
        return 0;
    }
    const int planeSize = static_cast<int>(src.size() / 3);
    const int count = planeSize / 32;
    dst.assign(static_cast<std::size_t>(count) * 256u, 0);
    for (int code = 0; code < count; ++code) {
        u8* out = &dst[static_cast<std::size_t>(code) * 256u];
        for (int y = 0; y < 16; ++y) {
            for (int x = 0; x < 16; ++x) {
                u8 px = 0;
                const int bx = (x < 8) ? 16 : 0;
                const int bit = 7 - (x & 7);
                for (int p = 0; p < 3; ++p) {
                    // tile16layout uses the same MSB-first plane significance
                    // as the 8x8 layout: source thirds 2,1,0 -> weights 4,2,1.
                    const int po = (2 - p) * planeSize;
                    const u8 b = src[po + code * 32 + bx + y];
                    const u8 planeBit = static_cast<u8>(1u << (2 - p));
                    if ((b >> bit) & 1)
                        px |= planeBit;
                }
                out[y * 16 + x] = px;
            }
        }
    }
    return count;
}

void BurgerTimeVideo::prepareGraphics(const std::vector<u8>& gfx1, const std::vector<u8>& gfx2) {
    decode8x8Chars(gfx1, decodedChars_);
    spriteCount_ = decode16x16(gfx1, decodedSprites_);
    bgCount_ = decode16x16(gfx2, decodedBg_);
}

void BurgerTimeVideo::plot16(const std::vector<u8>& decoded, int count, int code, int basePen,
                             int x, int y, bool fx, bool fy, bool transparent) {
    if (code < 0 || code >= count || decoded.empty()) return;
    const u8* tile = &decoded[static_cast<std::size_t>(code) * 256u];
    for (int dy = 0; dy < 16; ++dy) {
        const int yy = y + dy;
        if (yy < 8 || yy >= 248) continue;
        const int sy = fy ? 15 - dy : dy;
        for (int dx = 0; dx < 16; ++dx) {
            const int xx = x + dx;
            if (xx < 8 || xx >= 248) continue;
            const int sx = fx ? 15 - dx : dx;
            const u8 px = tile[sy * 16 + sx];
            if (transparent && px == 0) continue;
            raw_[yy * 256 + xx] = static_cast<u8>(basePen + px);
        }
    }
}

void BurgerTimeVideo::drawSprites(const std::array<u8,0x400>& vr, bool flip) {
    // BurgerTime has eight sprite entries interleaved through the first column
    // of the transposed video RAM. Draw order and the one-pixel Y adjustment
    // match the Data East driver.
    for (int i = 0, offs = 0; i < 8; ++i, offs += 0x80) {
        if ((vr[offs] & 1) == 0) continue;
        int x = 240 - vr[offs + 0x60];
        int y = 240 - vr[offs + 0x40];
        bool fx = (vr[offs] & 4) != 0;
        bool fy = (vr[offs] & 2) != 0;
        if (flip) {
            x = 240 - x;
            y = 240 - y;
            fx = !fx;
            fy = !fy;
        }
        y -= 1;
        const int code = vr[offs + 0x20];
        plot16(decodedSprites_, spriteCount_, code, 0, x, y, fx, fy, true);
        plot16(decodedSprites_, spriteCount_, code, 0, x, y + (flip ? -256 : 256), fx, fy, true);
    }
}

void BurgerTimeVideo::drawBackground(const std::vector<u8>& map, u8 scroll0, bool flip) {
    int tmap[4];
    int start = flip ? 0 : 1;
    for (int i = 0; i < 4; ++i) {
        tmap[i] = start | (scroll0 & 4);
        start = (start + 1) & 3;
    }

    int scroll = -((scroll0 & 3) << 8);
    for (int i = 0; i < 5; ++i, scroll += 256) {
        const int tileoffset = tmap[i & 3] * 0x100;
        if (scroll > 256) break;
        if (scroll < -256) continue;
        for (int offs = 0; offs < 0x100; ++offs) {
            int x = 240 - (16 * (offs / 16) + scroll) - 1;
            int y = 16 * (offs % 16);
            if (flip) {
                x = 240 - x;
                y = 240 - y;
            }
            const int index = tileoffset + offs;
            const int code = index >= 0 && index < static_cast<int>(map.size()) ? map[index] : 0;
            // BurgerTime background tiles use the second 8-color block.  In the
            // MAME driver, the draw call passes color 0, but that is combined with
            // the gfx element's own color base/granularity, so it does *not* mean
            // raw pen base 0.  Our simplified renderer therefore uses base pen 8 here.
            plot16(decodedBg_, bgCount_, code, 8, x, y, flip, flip, false);
        }
    }
}

void BurgerTimeVideo::render(const std::array<u8,0x400>& vr,
                             const std::array<u8,0x400>& cr,
                             const std::array<u8,16>& pr,
                             u8 scroll0, bool flip,
                             const std::vector<u8>& bgMap) {
    rebuildPaletteIfChanged(pr);
    raw_.fill(0);

    const bool backgroundEnabled = (scroll0 & 0x10) != 0;
    if (backgroundEnabled) drawBackground(bgMap, scroll0, flip);

    // Character layer. Pen 0 becomes transparent only when the background
    // playfield is enabled; without a background MAME draws chars opaque.
    for (int offs = 0; offs < 0x400; ++offs) {
        int tx = 31 - offs / 32;
        int ty = offs % 32;
        const int code = vr[offs] + 256 * (cr[offs] & 3);
        if (flip) {
            tx = 31 - tx;
            ty = 31 - ty;
        }
        if (code < 0 || code >= 1024 || decodedChars_.empty()) continue;
        const u8* tile = &decodedChars_[static_cast<std::size_t>(code) * 64u];
        for (int dy = 0; dy < 8; ++dy) {
            const int yy = ty * 8 + dy;
            if (yy < 8 || yy >= 248) continue;
            const int sy = flip ? 7 - dy : dy;
            for (int dx = 0; dx < 8; ++dx) {
                const int xx = tx * 8 + dx;
                if (xx < 8 || xx >= 248) continue;
                const int sx = flip ? 7 - dx : dx;
                const u8 px = tile[sy * 8 + sx];
                if (backgroundEnabled && px == 0) continue;
                raw_[yy * 256 + xx] = px;
            }
        }
    }

    drawSprites(vr, flip);

    // Driver orientation is ROT270. Crop the exact 240x240 active raster and
    // rotate 90 degrees counter-clockwise for the upright cabinet view.
    for (int y = 0; y < NativeHeight; ++y) {
        const int sx = 8 + (NativeWidth - 1 - y);
        for (int x = 0; x < NativeWidth; ++x) {
            const int sy = 8 + x;
            const u8 pen = raw_[sy * 256 + sx] & 15;
            framebuffer_[y * NativeWidth + x] = palette_[pen];
        }
    }
}

} // namespace board_burgertime
