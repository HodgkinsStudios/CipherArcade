// Taito SJ video hardware used by Elevator Action.
// Created by Jacob Hodgkins
#include "TaitoSJVideo.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <limits>

namespace board_elevatoraction {

namespace {
const u64 kInvalidGeneration = std::numeric_limits<u64>::max();
}

TaitoSJVideo::TaitoSJVideo()
    : framebuffer_(NativeWidth * NativeHeight, 0xff000000u),
      sprite_pen_(SurfaceSize, 0),
      decoded_generation_(kInvalidGeneration),
      palette_generation_(kInvalidGeneration),
      layer_flip_x_(false), layer_flip_y_(false), layer_state_valid_(false) {
    for (int i = 0; i < 3; ++i) {
        layer_[i].assign(SurfaceSize, 0);
        scrolled_[i].assign(SurfaceSize, 0);
    }
    reset();
}

void TaitoSJVideo::reset() {
    std::fill(framebuffer_.begin(), framebuffer_.end(), 0xff000000u);
    std::fill(sprite_pen_.begin(), sprite_pen_.end(), 0);
    for (int i = 0; i < 3; ++i) {
        std::fill(layer_[i].begin(), layer_[i].end(), 0);
        std::fill(scrolled_[i].begin(), scrolled_[i].end(), 0);
    }
    decoded_chars_.fill(0);
    decoded_sprites_.fill(0);
    palette_cache_.fill(0xff000000u);
    collision_.fill(0);
    decoded_generation_ = kInvalidGeneration;
    palette_generation_ = kInvalidGeneration;
    layer_vram_generation_.fill(kInvalidGeneration);
    layer_bank_.fill(-1);
    layer_color_.fill(-1);
    layer_flip_x_ = layer_flip_y_ = false;
    layer_state_valid_ = false;
    for (int i = 0; i < 32; ++i)
        for (int j = 0; j < 4; ++j)
            order_[i][j] = j;
}

void TaitoSJVideo::setPriorityPROM(const std::vector<u8>& p) {
    prom_ = p;
    if (prom_.size() < 256) prom_.resize(256, 0);
    for (int i = 0; i < 32; ++i) {
        int mask = 0;
        for (int j = 3; j >= 0; --j) {
            int data = prom_[0x10 * (i & 15) + mask] & 0x0f;
            data = (i & 0x10) ? (data >> 2) : (data & 3);
            data &= 3;
            mask |= 1 << data;
            order_[i][j] = data;
        }
    }
}

// The SJ RAM graphics layout is 3bpp with plane order { +0x1000, +0x800, +0 }.
// That order matters: reversing it preserves silhouettes but selects the wrong palette pen.
u8 TaitoSJVideo::rawCharPixel(const u8* r, int bank, int code, int x, int y) const {
    const int base = bank ? 0x1800 : 0;
    const int offs = (code & 0xff) * 8 + (y & 7);
    const int bit = (x & 7);
    // MAME's gfx decoder assigns the first listed plane the MSB.  With the
    // SJ layout { +0x1000, +0x0800, +0x0000 }, the electrical pen weights
    // are therefore 4, 2, 1 respectively.
    return static_cast<u8>((((r[base + 0x1000 + offs] >> bit) & 1) << 2) |
                           (((r[base + 0x0800 + offs] >> bit) & 1) << 1) |
                           (((r[base + 0x0000 + offs] >> bit) & 1) << 0));
}

u8 TaitoSJVideo::rawSpritePixel(const u8* r, int bank, int code, int x, int y) const {
    const int base = bank ? 0x1800 : 0;
    const int byteInSprite = (y < 8 ? y : 16 + (y - 8)) + (x >= 8 ? 8 : 0);
    const int bit = (x & 7);
    const int offs = (code & 0x3f) * 32 + byteInSprite;
    return static_cast<u8>((((r[base + 0x1000 + offs] >> bit) & 1) << 2) |
                           (((r[base + 0x0800 + offs] >> bit) & 1) << 1) |
                           (((r[base + 0x0000 + offs] >> bit) & 1) << 0));
}

void TaitoSJVideo::rebuildDecodedGraphics(const u8* r) {
    for (int bank = 0; bank < 2; ++bank) {
        for (int code = 0; code < 256; ++code) {
            const int base = (bank * 256 + code) * 64;
            for (int y = 0; y < 8; ++y)
                for (int x = 0; x < 8; ++x)
                    decoded_chars_[base + y * 8 + x] = rawCharPixel(r, bank, code, x, y);
        }
        for (int code = 0; code < 64; ++code) {
            const int base = (bank * 64 + code) * 256;
            for (int y = 0; y < 16; ++y)
                for (int x = 0; x < 16; ++x)
                    decoded_sprites_[base + y * 16 + x] = rawSpritePixel(r, bank, code, x, y);
        }
    }
}

u8 TaitoSJVideo::charPixel(int bank, int code, int x, int y) const {
    return decoded_chars_[((bank & 1) * 256 + (code & 0xff)) * 64 + (y & 7) * 8 + (x & 7)];
}

u8 TaitoSJVideo::spritePixel(int bank, int code, int x, int y) const {
    return decoded_sprites_[((bank & 1) * 64 + (code & 0x3f)) * 256 + (y & 15) * 16 + (x & 15)];
}

u32 TaitoSJVideo::paletteColor(const u8* p, int pen) const {
    pen &= 63;
    const u8 a = p[pen * 2];
    const u8 b = p[pen * 2 + 1];
    const int rb[3] = { ((~b) >> 6) & 1, ((~b) >> 7) & 1, ((~a) >> 0) & 1 };
    const int gb[3] = { ((~b) >> 3) & 1, ((~b) >> 4) & 1, ((~b) >> 5) & 1 };
    const int bb[3] = { ((~b) >> 0) & 1, ((~b) >> 1) & 1, ((~b) >> 2) & 1 };
    const double w[3] = { 1.0 / 1000.0, 1.0 / 470.0, 1.0 / 270.0 };
    const double total = w[0] + w[1] + w[2];
    const auto convert = [&](const int bits[3]) -> int {
        return static_cast<int>(std::lround(255.0 *
            (bits[0] * w[0] + bits[1] * w[1] + bits[2] * w[2]) / total));
    };
    const int red = convert(rb), green = convert(gb), blue = convert(bb);
    return 0xff000000u | (static_cast<u32>(red) << 16) |
           (static_cast<u32>(green) << 8) | static_cast<u32>(blue);
}

void TaitoSJVideo::rebuildPalette(const u8* p) {
    for (int i = 0; i < 64; ++i) palette_cache_[i] = paletteColor(p, i);
}

void TaitoSJVideo::buildLayer(int which, const u8* tm, int bank, int color, bool fx, bool fy) {
    std::vector<u8>& out = layer_[which];
    std::fill(out.begin(), out.end(), 0);
    for (int offs = 0; offs < 0x400; ++offs) {
        int tx = offs & 31;
        int ty = offs >> 5;
        if (fx) tx = 31 - tx;
        if (fy) ty = 31 - ty;
        const int code = tm[offs];
        for (int py = 0; py < 8; ++py) {
            const int gy = fy ? 7 - py : py;
            u8* dst = &out[(ty * 8 + py) * 256 + tx * 8];
            for (int px = 0; px < 8; ++px) {
                const int gx = fx ? 7 - px : px;
                const u8 pix = charPixel(bank, code, gx, gy);
                if (pix) dst[px] = static_cast<u8>((color << 3) | pix);
            }
        }
    }
}

bool TaitoSJVideo::sampleLayer(const std::vector<u8>& l, int which, int x, int y,
                               const u8* cs, const u8* scr, bool fx, bool fy, u8& pen) const {
    static const int fudge1[3] = { 3, 1, -1 };
    static const int fudge2[3] = { 8, 10, 12 };
    int scrollx = scr[which * 2];
    if (fx)
        scrollx = (scrollx & 0xf8) + ((scrollx + fudge1[which]) & 7) + fudge2[which];
    else
        scrollx = -(scrollx & 0xf8) + ((scrollx + fudge1[which]) & 7) + fudge2[which];

    const int sourceX = (x - scrollx) & 255;
    const int column = (sourceX >> 3) & 31;
    int scrolly;
    if (fy) {
        const int index = 31 - column;
        scrolly = cs[which * 32 + index] + scr[which * 2 + 1];
    } else {
        scrolly = -cs[which * 32 + column] - scr[which * 2 + 1];
    }
    const int sourceY = (y - scrolly) & 255;
    pen = l[sourceY * 256 + sourceX];
    return pen != 0;
}

void TaitoSJVideo::buildScrolledLayer(int which, const u8* cs, const u8* scr,
                                      bool fx, bool fy, bool enabled) {
    std::vector<u8>& dst = scrolled_[which];
    if (!enabled) {
        std::fill(dst.begin(), dst.end(), 0);
        return;
    }
    for (int y = 0; y < 256; ++y) {
        u8* row = &dst[y * 256];
        for (int x = 0; x < 256; ++x) {
            u8 p = 0;
            sampleLayer(layer_[which], which, x, y, cs, scr, fx, fy, p);
            row[x] = p;
        }
    }
}

bool TaitoSJVideo::spriteActive(const u8* sp, int page, int which, u8& sx, u8& sy) const {
    const int offs = page + which * 4;
    sx = static_cast<u8>(sp[offs] - 1);
    sy = static_cast<u8>(240 - sp[offs + 1]);
    return sy < 240;
}

void TaitoSJVideo::checkSpriteSpriteCollision(const u8* sp, int page, bool spritesOn) {
    if (!spritesOn) return;

    for (int which1 = 0; which1 < 0x20; ++which1) {
        if (which1 >= 0x10 && which1 <= 0x17) continue;
        u8 sx1, sy1;
        if (!spriteActive(sp, page, which1, sx1, sy1)) continue;
        const int o1 = page + which1 * 4;
        const int bank1 = (sp[o1 + 3] & 0x40) ? 1 : 0;
        const int code1 = sp[o1 + 3] & 0x3f;
        const bool flipx1 = (sp[o1 + 2] & 0x01) != 0;
        const bool flipy1 = (sp[o1 + 2] & 0x02) != 0;

        for (int which2 = which1 + 1; which2 < 0x20; ++which2) {
            if (which2 >= 0x10 && which2 <= 0x17) continue;
            u8 sx2, sy2;
            if (!spriteActive(sp, page, which2, sx2, sy2)) continue;

            // The board's coarse comparator is 8-bit/wrapping; MAME models it as int8_t deltas.
            if (std::abs(static_cast<int>(static_cast<s8>(sx1)) - static_cast<int>(static_cast<s8>(sx2))) >= 16 ||
                std::abs(static_cast<int>(static_cast<s8>(sy1)) - static_cast<int>(static_cast<s8>(sy2))) >= 16)
                continue;

            const int minx = std::max<int>(sx1, sx2);
            const int miny = std::max<int>(sy1, sy2);
            const int maxx = std::min<int>(static_cast<int>(sx1) + 16, static_cast<int>(sx2) + 16);
            const int maxy = std::min<int>(static_cast<int>(sy1) + 16, static_cast<int>(sy2) + 16);
            if (minx >= maxx || miny >= maxy) continue;

            const int o2 = page + which2 * 4;
            const int bank2 = (sp[o2 + 3] & 0x40) ? 1 : 0;
            const int code2 = sp[o2 + 3] & 0x3f;
            const bool flipx2 = (sp[o2 + 2] & 0x01) != 0;
            const bool flipy2 = (sp[o2 + 2] & 0x02) != 0;
            bool hit = false;

            for (int y = miny; y < maxy && !hit; ++y) {
                for (int x = minx; x < maxx; ++x) {
                    int x1 = x - sx1, y1 = y - sy1;
                    int x2 = x - sx2, y2 = y - sy2;
                    if (flipx1) x1 = 15 - x1;
                    if (flipy1) y1 = 15 - y1;
                    if (flipx2) x2 = 15 - x2;
                    if (flipy2) y2 = 15 - y2;
                    if (spritePixel(bank1, code1, x1, y1) && spritePixel(bank2, code2, x2, y2)) {
                        hit = true;
                        break;
                    }
                }
            }

            if (hit) {
                // Hardware marks only the later sprite. Sprite 31 is physically first in the list.
                const int marked = (which2 == 0x1f) ? which1 : which2;
                int reg = marked >> 3;
                if (reg == 3) reg = 2;
                collision_[reg] |= static_cast<u8>(1u << (marked & 7));
            }
        }
    }
}

void TaitoSJVideo::checkSpriteLayerCollision(const u8* sp, int page, u8 vm,
                                             bool fx, bool fy) {
    if (!(vm & 0x80)) return;
    const bool layerEnabled[3] = { (vm & 0x10) != 0, (vm & 0x20) != 0, (vm & 0x40) != 0 };

    for (int which = 0; which < 0x20; ++which) {
        if (which >= 0x10 && which <= 0x17) continue;
        u8 sx, sy;
        if (!spriteActive(sp, page, which, sx, sy)) continue;
        const int offs = page + which * 4;
        const int bank = (sp[offs + 3] & 0x40) ? 1 : 0;
        const int code = sp[offs + 3] & 0x3f;
        bool sfx = (sp[offs + 2] & 0x01) != 0;
        bool sfy = (sp[offs + 2] & 0x02) != 0;

        if (fx) { sx = static_cast<u8>(238 - sx); sfx = !sfx; }
        if (fy) { sy = static_cast<u8>(242 - sy); sfy = !sfy; }

        for (int py = 0; py < 16; ++py) {
            const int yy = static_cast<int>(sy) + py;
            if (yy < 0 || yy > 255) continue;
            const int gy = sfy ? 15 - py : py;
            for (int px = 0; px < 16; ++px) {
                const int xx = static_cast<int>(sx) + px;
                if (xx < 0 || xx > 255) continue;
                const int gx = sfx ? 15 - px : px;
                if (!spritePixel(bank, code, gx, gy)) continue;
                const int pos = yy * 256 + xx;
                if (layerEnabled[0] && scrolled_[0][pos]) collision_[3] |= 0x01;
                if (layerEnabled[1] && scrolled_[1][pos]) collision_[3] |= 0x02;
                if (layerEnabled[2] && scrolled_[2][pos]) collision_[3] |= 0x04;
                if ((collision_[3] & 7) == 7) break;
            }
        }
    }
}

void TaitoSJVideo::renderSprites(const u8* sp, int page, const u8* cb,
                                 bool fx, bool fy, bool spritesOn) {
    std::fill(sprite_pen_.begin(), sprite_pen_.end(), 0);
    if (!spritesOn) return;

    const int clipMinX = fx ? 1 : 3;
    const int clipMaxX = fx ? 252 : 254;
    const int clipMinY = 16;
    const int clipMaxY = 239;

    // SJ order is 30,29,...,0,31. Later draws replace earlier sprite pixels.
    for (int s = 0x1f; s >= 0; --s) {
        const int which = (s - 1) & 0x1f;
        if (which >= 0x10 && which <= 0x17) continue;
        u8 sx, sy;
        if (!spriteActive(sp, page, which, sx, sy)) continue;

        const int offs = page + which * 4;
        const int code = sp[offs + 3] & 0x3f;
        const int bank = (sp[offs + 3] & 0x40) ? 1 : 0;
        const int color = 2 * ((cb[1] >> 4) & 3) + ((sp[offs + 2] >> 2) & 1);
        bool sfx = (sp[offs + 2] & 0x01) != 0;
        bool sfy = (sp[offs + 2] & 0x02) != 0;

        if (fx) { sx = static_cast<u8>(238 - sx); sfx = !sfx; }
        if (fy) { sy = static_cast<u8>(242 - sy); sfy = !sfy; }

        for (int wrap = 0; wrap < 2; ++wrap) {
            const int drawx = static_cast<int>(sx) - (wrap ? 256 : 0);
            for (int py = 0; py < 16; ++py) {
                const int yy = static_cast<int>(sy) + py;
                if (yy < clipMinY || yy > clipMaxY) continue;
                const int gy = sfy ? 15 - py : py;
                for (int px = 0; px < 16; ++px) {
                    const int xx = drawx + px;
                    if (xx < clipMinX || xx > clipMaxX) continue;
                    const int gx = sfx ? 15 - px : px;
                    const u8 pix = spritePixel(bank, code, gx, gy);
                    if (pix) sprite_pen_[yy * 256 + xx] = static_cast<u8>((color << 3) | pix);
                }
            }
        }
    }
}

void TaitoSJVideo::renderFrame(const u8* r,
                               const u8* v0, const u8* v1, const u8* v2,
                               const u8* cs, const u8* sp, const u8* pal,
                               const u8* scr, const u8* cb, u8 vm, u8 pri,
                               u64 charGeneration,
                               const std::array<u64,3>& vramGeneration,
                               u64 paletteGeneration) {
    const bool fx = (vm & 0x01) != 0;
    const bool fy = (vm & 0x02) != 0;
    const bool spritesOn = (vm & 0x80) != 0;
    const int page = (vm & 0x04) ? 0x80 : 0;

    if (decoded_generation_ != charGeneration) {
        rebuildDecodedGraphics(r);
        decoded_generation_ = charGeneration;
        layer_state_valid_ = false;
    }
    if (palette_generation_ != paletteGeneration) {
        rebuildPalette(pal);
        palette_generation_ = paletteGeneration;
    }

    const int bank[3] = { (cb[0] & 0x08) ? 1 : 0,
                          (cb[0] & 0x80) ? 1 : 0,
                          (cb[1] & 0x08) ? 1 : 0 };
    const int color[3] = { cb[0] & 7, (cb[0] >> 4) & 7, cb[1] & 7 };
    const u8* maps[3] = { v0, v1, v2 };

    for (int i = 0; i < 3; ++i) {
        const bool dirty = !layer_state_valid_ || layer_vram_generation_[i] != vramGeneration[i] ||
                           layer_bank_[i] != bank[i] || layer_color_[i] != color[i] ||
                           layer_flip_x_ != fx || layer_flip_y_ != fy;
        if (dirty) {
            buildLayer(i, maps[i], bank[i], color[i], fx, fy);
            layer_vram_generation_[i] = vramGeneration[i];
            layer_bank_[i] = bank[i];
            layer_color_[i] = color[i];
        }
    }
    layer_flip_x_ = fx;
    layer_flip_y_ = fy;
    layer_state_valid_ = true;

    for (int i = 0; i < 3; ++i)
        buildScrolledLayer(i, cs, scr, fx, fy, (vm & (0x10 << i)) != 0);

    // Collision latches are intentionally NOT cleared here. The SJ hardware keeps them
    // asserted until the program writes HTCLR at D508.
    checkSpriteSpriteCollision(sp, page, spritesOn);
    checkSpriteLayerCollision(sp, page, vm, fx, fy);
    renderSprites(sp, page, cb, fx, fy, spritesOn);

    const u8 background = static_cast<u8>(8 * (cb[1] & 7));
    const int* drawOrder = order_[pri & 31];
    for (int oy = 0; oy < NativeHeight; ++oy) {
        const int y = oy + 16;
        u32* dst = &framebuffer_[oy * NativeWidth];
        for (int x = 0; x < 256; ++x) {
            const int pos = y * 256 + x;
            u8 finalPen = background;
            for (int q = 0; q < 4; ++q) {
                const int which = drawOrder[q];
                if (which == 0) {
                    if (spritesOn && sprite_pen_[pos]) finalPen = sprite_pen_[pos];
                } else {
                    const int layer = which - 1;
                    if ((vm & (0x10 << layer)) && scrolled_[layer][pos])
                        finalPen = scrolled_[layer][pos];
                }
            }
            dst[x] = palette_cache_[finalPen & 63];
        }
    }
}

} // namespace board_elevatoraction
