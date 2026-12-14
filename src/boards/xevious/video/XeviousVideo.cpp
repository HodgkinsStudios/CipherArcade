// Created by Jacob Hodgkins
#include "XeviousVideo.h"

#include <algorithm>

namespace board_xevious {
namespace {

const int kHardwareWidth = 288;
const int kHardwareHeight = 224;
const int kForegroundElements = 512;
const int kBackgroundElements = 512;
const int kSpriteElements = 320;
const int kSpriteRegionHalfBits = 0x5000 * 8;
const u8 kTransparentIndirect = 0x80;

int wrapCode(int code, int elementCount) {
    if (elementCount <= 0) return 0;
    code %= elementCount;
    if (code < 0) code += elementCount;
    return code;
}

} // namespace

XeviousVideo::XeviousVideo()
    : hw_(kHardwareWidth * kHardwareHeight),
      fb_(NativeWidth * NativeHeight) {
    reset();
}

void XeviousVideo::reset() {
    std::fill(hw_.begin(), hw_.end(), 0xff000000u);
    std::fill(fb_.begin(), fb_.end(), 0xff000000u);
}

int XeviousVideo::bit(const std::vector<u8>& rom, int bitOffset) {
    if (bitOffset < 0 || std::size_t(bitOffset >> 3) >= rom.size()) return 0;
    return (rom[bitOffset >> 3] >> (7 - (bitOffset & 7))) & 1;
}

void XeviousVideo::installGfx(const std::vector<u8>& foreground,
                              const std::vector<u8>& background,
                              const std::vector<u8>& sprites,
                              const std::vector<u8>& proms) {
    fgrom_ = foreground;
    bgrom_ = background;

    // MAME's Xevious gfx3 region is 0xa000 bytes.  The first 0x7000 bytes
    // come directly from the four sprite ROMs; 0x7000-0x8fff is an unpacked
    // copy of the high nibble of xvi_18.4r and 0x9000-0x9fff is empty so the
    // third sprite bank decodes as three bits per pixel with plane 2 = 0.
    sprrom_.assign(0xa000, 0);
    for (std::size_t i = 0; i < std::min<std::size_t>(0x7000, sprites.size()); ++i)
        sprrom_[i] = sprites[i];
    if (sprrom_.size() >= 0x9000) {
        for (std::size_t i = 0; i < 0x2000; ++i)
            sprrom_[0x7000 + i] = u8(sprrom_[0x5000 + i] >> 4);
    }

    // Three 256x4 palette PROMs.  Xevious only uses the first 128 entries.
    colors_.fill(0xff000000u);
    if (proms.size() >= 0x300) {
        const auto component = [](u8 value) {
            return 0x0e * ((value >> 0) & 1) +
                   0x1f * ((value >> 1) & 1) +
                   0x43 * ((value >> 2) & 1) +
                   0x8f * ((value >> 3) & 1);
        };
        for (int i = 0; i < 128; ++i) {
            const int r = component(proms[i]);
            const int g = component(proms[0x100 + i]);
            const int b = component(proms[0x200 + i]);
            colors_[i] = 0xff000000u | (u32(r) << 16) | (u32(g) << 8) | u32(b);
        }
    }
    colors_[kTransparentIndirect] = 0xff000000u;

    // Background lookup PROMs: two 512x4 halves combine into one 8-bit
    // indirect palette index for each of 128 colors * 4 pens.
    for (int i = 0; i < 512; ++i) {
        bgpens_[i] = proms.size() >= 0x700
            ? u8((proms[0x300 + i] & 0x0f) | ((proms[0x500 + i] & 0x0f) << 4))
            : 0;
    }

    // Sprite lookup PROMs use bit 7 as the hardware transparency selector.
    for (int i = 0; i < 512; ++i) {
        if (proms.size() >= 0xb00) {
            const int c = (proms[0x700 + i] & 0x0f) |
                          ((proms[0x900 + i] & 0x0f) << 4);
            sppens_[i] = (c & 0x80) ? u8(c & 0x7f) : kTransparentIndirect;
        } else {
            sppens_[i] = kTransparentIndirect;
        }
    }

    // Foreground characters bypass the lookup PROM.  Pen 0 is transparent;
    // pen 1 selects the six-bit foreground color directly.
    for (int i = 0; i < 128; ++i)
        fgpens_[i] = (i & 1) ? u8(i >> 1) : kTransparentIndirect;
}

int XeviousVideo::fgPixel(int code, int x, int y) const {
    code = wrapCode(code, kForegroundElements);
    return bit(fgrom_, code * 64 + y * 8 + x);
}

int XeviousVideo::bgPixel(int code, int x, int y) const {
    code = wrapCode(code, kBackgroundElements);
    const int planeBytes = int(bgrom_.size() / 2);
    const int base = code * 64 + y * 8 + x;

    // gfx_layout planes are specified MSB -> LSB by MAME's gfx decoder.
    // bgcharlayout is { 0, RGN_FRAC(1,2) }, therefore ROM xvi_13.3c is
    // pen bit 1 and xvi_14.3d is pen bit 0.
    return (bit(bgrom_, base) << 1) |
           bit(bgrom_, planeBytes * 8 + base);
}

int XeviousVideo::spPixel(int code, int x, int y) const {
    code = wrapCode(code, kSpriteElements);

    // spritelayout_xevious:
    //   planes { RGN_FRAC(1,2)+4, 0, 4 }
    //   x      { STEP4(0*8,1), STEP4(8*8,1), STEP4(16*8,1), STEP4(24*8,1) }
    //   y      { STEP8(0*8,8), STEP8(32*8,8) }
    //   char increment 64*8 bits
    // MAME assigns the first listed plane the highest pen bit, so the plane
    // at half+4 is bit 2, offset 0 is bit 1, and offset 4 is bit 0.
    const int xOffset = (x / 4) * 64 + (x & 3);
    const int yOffset = (y < 8) ? (y * 8) : ((32 + y - 8) * 8);
    const int base = code * 64 * 8 + yOffset + xOffset;

    return (bit(sprrom_, kSpriteRegionHalfBits + base + 4) << 2) |
           (bit(sprrom_, base) << 1) |
           bit(sprrom_, base + 4);
}

void XeviousVideo::plotHw(int x, int y, u8 indirect) {
    if (unsigned(x) >= unsigned(kHardwareWidth) ||
        unsigned(y) >= unsigned(kHardwareHeight))
        return;
    hw_[std::size_t(y) * kHardwareWidth + x] =
        colors_[indirect <= kTransparentIndirect ? indirect : kTransparentIndirect];
}

void XeviousVideo::drawSpriteTile(int code, int color, bool flipX, bool flipY,
                                  int sx, int sy) {
    code = wrapCode(code, kSpriteElements);
    color &= 0x3f;

    for (int y = 0; y < 16; ++y) {
        for (int x = 0; x < 16; ++x) {
            const int px = flipX ? 15 - x : x;
            const int py = flipY ? 15 - y : y;
            const int pen = spPixel(code, px, py);
            const u8 indirect = sppens_[color * 8 + pen];
            if (indirect != kTransparentIndirect)
                plotHw(sx + x, sy + y, indirect);
        }
    }
}

void XeviousVideo::render(const std::array<u8,0x800>& sr1,
                          const std::array<u8,0x800>& sr2,
                          const std::array<u8,0x800>& sr3,
                          const std::array<u8,0x800>& fgc,
                          const std::array<u8,0x800>& bgc,
                          const std::array<u8,0x800>& fgv,
                          const std::array<u8,0x800>& bgv,
                          int bgx, int fgx, int bgy, int fgy, bool flip) {
    std::fill(hw_.begin(), hw_.end(), colors_[0]);

    // Background tilemap: 64x32 8x8 tiles.  These offsets reproduce MAME's
    // Xevious set_scrolldx(-20, 288+27) / set_scrolldy(-16, -16), including
    // the tilemap-global X/Y mirror in cocktail flip-screen mode.
    for (int y = 0; y < kHardwareHeight; ++y) {
        for (int x = 0; x < kHardwareWidth; ++x) {
            const int px = flip ? ((x - bgx + 27) & 511) : ((x + bgx + 20) & 511);
            const int py = flip ? ((y - bgy + 16) & 255) : ((y + bgy + 16) & 255);
            int tx = px >> 3;
            int ty = py >> 3;
            int ix = px & 7;
            int iy = py & 7;
            if (flip) {
                tx = 63 - tx;
                ty = 31 - ty;
            }

            const int index = ty * 64 + tx;
            const u8 code0 = bgv[index];
            const u8 attr = bgc[index];
            const int code = code0 + ((attr & 0x01) << 8);
            const int color = ((attr & 0x3c) >> 2) |
                              ((code0 & 0x80) >> 3) |
                              ((attr & 0x03) << 5);
            const bool flipX = bool(attr & 0x40) ^ flip;
            const bool flipY = bool(attr & 0x80) ^ flip;
            if (flipX) ix = 7 - ix;
            if (flipY) iy = 7 - iy;

            plotHw(x, y, bgpens_[(color & 0x7f) * 4 + bgPixel(code, ix, iy)]);
        }
    }

    // Sprites: the last 0x80 bytes of each shared sprite-RAM bank hold 64
    // two-byte sprite descriptors.  Draw in ascending descriptor order, just
    // like the original driver; later descriptors naturally overdraw earlier.
    for (int offset = 0; offset < 0x80; offset += 2) {
        const int q = 0x780 + offset;
        if (sr3[q + 1] & 0x40) continue;

        int code = (sr2[q] & 0x80) ? ((sr3[q] & 0x3f) + 0x100) : sr3[q];
        const int color = sr3[q + 1] & 0x7f;
        bool flipX = bool(sr2[q] & 0x04);
        bool flipY = bool(sr2[q] & 0x08);
        const int sx = sr1[q + 1] - 40 + 0x100 * (sr2[q + 1] & 1);
        const int sy = 28 * 8 - sr1[q] - 1;
        if (flip) {
            flipX = !flipX;
            flipY = !flipY;
        }

        const bool doubleWidth = bool(sr2[q] & 0x01);
        const bool doubleHeight = bool(sr2[q] & 0x02);
        if (doubleHeight) {
            if (doubleWidth) {
                code &= ~3;
                drawSpriteTile(code + 3, color, flipX, flipY,
                               flipX ? sx : sx + 16, flipY ? sy - 16 : sy);
                drawSpriteTile(code + 1, color, flipX, flipY,
                               flipX ? sx : sx + 16, flipY ? sy : sy - 16);
            }
            code &= ~2;
            drawSpriteTile(code + 2, color, flipX, flipY,
                           flipX ? sx + 16 : sx, flipY ? sy - 16 : sy);
            drawSpriteTile(code, color, flipX, flipY,
                           flipX ? sx + 16 : sx, flipY ? sy : sy - 16);
        } else if (doubleWidth) {
            code &= ~1;
            drawSpriteTile(code, color, flipX, flipY,
                           flipX ? sx + 16 : sx, flipY ? sy - 16 : sy);
            drawSpriteTile(code + 1, color, flipX, flipY,
                           flipX ? sx : sx + 16, flipY ? sy - 16 : sy);
        } else {
            drawSpriteTile(code, color, flipX, flipY, sx, sy);
        }
    }

    // Foreground tilemap.  In flip-screen mode Xevious selects its second,
    // pre-X-flipped character set.  MAME's global X flip cancels that callback
    // X flip; Y remains globally inverted.  Foreground pen 0 is transparent.
    for (int y = 0; y < kHardwareHeight; ++y) {
        for (int x = 0; x < kHardwareWidth; ++x) {
            const int px = flip ? ((x - fgx + 32) & 511) : ((x + fgx + 32) & 511);
            const int py = flip ? ((y - fgy + 22) & 255) : ((y + fgy + 18) & 255);
            int tx = px >> 3;
            int ty = py >> 3;
            int ix = px & 7;
            int iy = py & 7;
            if (flip) {
                tx = 63 - tx;
                ty = 31 - ty;
            }

            const int index = ty * 64 + tx;
            const u8 attr = fgc[index];
            const int code = fgv[index] + (flip ? 0x100 : 0);
            const int color = ((attr & 0x03) << 4) | ((attr & 0x3c) >> 2);
            const bool flipX = bool(attr & 0x40);
            const bool flipY = bool(attr & 0x80) ^ flip;
            if (flipX) ix = 7 - ix;
            if (flipY) iy = 7 - iy;

            const u8 indirect = fgpens_[(color & 0x3f) * 2 + fgPixel(code, ix, iy)];
            if (indirect != kTransparentIndirect)
                plotHw(x, y, indirect);
        }
    }

    // Xevious is ROT90.  Rotate the 288x224 hardware raster clockwise into
    // the emulator's raw portrait framebuffer (224x288).
    for (int y = 0; y < kHardwareHeight; ++y) {
        for (int x = 0; x < kHardwareWidth; ++x) {
            fb_[std::size_t(x) * NativeWidth + (NativeWidth - 1 - y)] =
                hw_[std::size_t(y) * kHardwareWidth + x];
        }
    }
}

} // namespace board_xevious
