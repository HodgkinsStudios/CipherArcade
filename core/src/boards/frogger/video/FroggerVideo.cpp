#include "FroggerVideo.h"
#include <algorithm>
#include <cmath>

namespace board_frogger {
namespace {

u32 argb(int r, int g, int b) {
    r = std::max(0, std::min(255, r));
    g = std::max(0, std::min(255, g));
    b = std::max(0, std::min(255, b));
    return 0xff000000u | (static_cast<u32>(r) << 16) | (static_cast<u32>(g) << 8) | static_cast<u32>(b);
}

}

FroggerVideo::FroggerVideo()
    : raw_framebuffer_(RawWidth*RawHeight, 0xff000000u),
      framebuffer_(NativeWidth*NativeHeight, 0xff000000u) {
    decoded_chars_.fill(0);
    decoded_sprites_.fill(0);
    palette_.fill(0xff000000u);
}

void FroggerVideo::reset() {
    std::fill(raw_framebuffer_.begin(), raw_framebuffer_.end(), 0xff000000u);
    std::fill(framebuffer_.begin(), framebuffer_.end(), 0xff000000u);
}

void FroggerVideo::setGraphicsROM(const std::vector<u8>& data) {
    gfx_rom_ = data;
    if (gfx_rom_.size() > 0x1000) gfx_rom_.resize(0x1000);
    if (gfx_rom_.size() < 0x1000) gfx_rom_.resize(0x1000, 0);

    // Original Frogger has D0/D1 swapped on the second graphics ROM.
    for (std::size_t i = 0x800; i < 0x1000; ++i) {
        const u8 v = gfx_rom_[i];
        gfx_rom_[i] = static_cast<u8>((v & 0xfcu) | ((v & 0x01u) << 1) | ((v & 0x02u) >> 1));
    }
    decodeGraphics();
}

void FroggerVideo::setColorPROM(const std::vector<u8>& data) {
    prom_ = data;
    if (prom_.size() > 0x20) prom_.resize(0x20);
    if (prom_.size() < 0x20) prom_.resize(0x20, 0);
    rebuildPalette();
}

void FroggerVideo::decodeGraphics() {
    // MAME galaxian_charlayout / galaxian_spritelayout. Each 0x800 half is one bitplane.
    for (int code = 0; code < 256; ++code) {
        for (int y = 0; y < 8; ++y) {
            const std::size_t off = static_cast<std::size_t>(code*8 + y);
            const u8 p0 = gfx_rom_[off];
            const u8 p1 = gfx_rom_[0x800 + off];
            for (int x = 0; x < 8; ++x) {
                // MAME's gfx decoder assigns the first listed plane to the
                // most-significant pen bit.  The Galaxian/Super Cobra layout
                // lists ROM half 0 first and ROM half 1 second, so half 0 is
                // pen bit 1 and half 1 is pen bit 0.
                decoded_chars_[static_cast<std::size_t>(code)*64 + y*8 + x] =
                    static_cast<u8>(((p1 >> (7-x)) & 1u) | (((p0 >> (7-x)) & 1u) << 1));
            }
        }
    }

    for (int code = 0; code < 64; ++code) {
        for (int y = 0; y < 16; ++y) {
            for (int x = 0; x < 16; ++x) {
                const int byteY = (y < 8) ? y : (16 + y - 8);
                const int byteX = (x < 8) ? 0 : 8;
                const std::size_t off = static_cast<std::size_t>(code*32 + byteY + byteX);
                const int bit = 7 - (x & 7);
                const u8 pen = static_cast<u8>(((gfx_rom_[0x800 + off] >> bit) & 1u) |
                    (((gfx_rom_[off] >> bit) & 1u) << 1));
                decoded_sprites_[static_cast<std::size_t>(code)*256 + y*16 + x] = pen;
            }
        }
    }
}

void FroggerVideo::rebuildPalette() {
    // Exact Galaxian resistor-weight result used by the MAME driver for the
    // 1k/470/220 R/G and 470/220 B ladders, each with a 470-ohm pulldown.
    // All three networks share one autoscale to RGB_MAXIMUM=224; therefore
    // blue must *not* be independently normalized to 224.
    static const double rgWeight[3] = {
        29.192841, 62.112428, 132.694732
    };
    static const double bWeight[2] = {
        69.170037, 147.772353
    };
    for (int i = 0; i < 32; ++i) {
        const u8 v = prom_[static_cast<std::size_t>(i)];
        const int r = static_cast<int>(std::lround(((v>>0)&1)*rgWeight[0] +
                                                   ((v>>1)&1)*rgWeight[1] +
                                                   ((v>>2)&1)*rgWeight[2]));
        const int g = static_cast<int>(std::lround(((v>>3)&1)*rgWeight[0] +
                                                   ((v>>4)&1)*rgWeight[1] +
                                                   ((v>>5)&1)*rgWeight[2]));
        const int b = static_cast<int>(std::lround(((v>>6)&1)*bWeight[0] +
                                                   ((v>>7)&1)*bWeight[1]));
        palette_[static_cast<std::size_t>(i)] = argb(r,g,b);
    }
}

u8 FroggerVideo::charPixel(u8 code, int x, int y) const {
    return decoded_chars_[static_cast<std::size_t>(code)*64u + static_cast<std::size_t>(y*8+x)];
}

u8 FroggerVideo::spritePixel(u8 code, int x, int y) const {
    return decoded_sprites_[static_cast<std::size_t>(code & 0x3f)*256u + static_cast<std::size_t>(y*16+x)];
}

void FroggerVideo::render(const std::array<u8,0x400>& videoRam,
                          const std::array<u8,0x100>& objectRam,
                          bool flipX, bool flipY) {
    const u32 blue = argb(0,0,0x47);
    const u32 black = argb(0,0,0);

    // Visible board raster is Y=16..239 of the 256x264 timing domain.
    for (int vy = 0; vy < RawHeight; ++vy) {
        const int destBoardY = vy + 16;
        for (int x = 0; x < RawWidth; ++x) {
            const bool blueSide = flipX ? (x >= 128) : (x < 128);
            u32 colorOut = blueSide ? blue : black;

            // Tilemap is 32x32 with an independent vertical scroll per column.
            const int logicalX = flipX ? (255 - x) : x;
            const int logicalY = flipY ? (255 - destBoardY) : destBoardY;
            const int column = (logicalX >> 3) & 31;
            const int scroll = nibbleSwap(objectRam[static_cast<std::size_t>(column*2)]);
            const int sourceY = (logicalY + scroll) & 0xff;
            const int tileIndex = ((sourceY >> 3) * 32 + column) & 0x3ff;
            const u8 code = videoRam[static_cast<std::size_t>(tileIndex)];
            const u8 attr = objectRam[static_cast<std::size_t>(column*2+1)];
            const u8 group = froggerColor(static_cast<u8>(attr & 7));
            const u8 pen = charPixel(code, logicalX & 7, sourceY & 7);
            if (pen != 0) colorOut = palette_[static_cast<std::size_t>(group*4 + pen) & 31u];
            raw_framebuffer_[static_cast<std::size_t>(vy)*RawWidth + x] = colorOut;
        }
    }

    drawSprites(objectRam, flipX, flipY);
    rotateRawToDisplay();
}

void FroggerVideo::drawSprites(const std::array<u8,0x100>& objectRam, bool flipX, bool flipY) {
    const std::size_t baseOff = 0x40;
    // Hardware line buffer gives lower sprite numbers priority, so render 7 -> 0.
    for (int sprnum = 7; sprnum >= 0; --sprnum) {
        const u8* base = &objectRam[baseOff + static_cast<std::size_t>(sprnum*4)];
        const u8 base0 = nibbleSwap(base[0]);
        int sy = (240 - (static_cast<int>(base0) - (sprnum < 3 ? 1 : 0))) & 0xff;
        int sx = (static_cast<int>(base[3]) + 1) & 0xff;
        u8 code = static_cast<u8>(base[1] & 0x3f);
        bool fx = (base[1] & 0x40) != 0;
        bool fy = (base[1] & 0x80) != 0;
        const u8 group = froggerColor(static_cast<u8>(base[2] & 7));

        if (flipX) { sx = (240 - sx) & 0xff; fx = !fx; }
        if (flipY) { sy = (240 - sy) & 0xff; fy = !fy; }

        for (int py = 0; py < 16; ++py) {
            const int boardY = sy + py;
            if (boardY < 16 || boardY >= 240) continue;
            const int srcY = fy ? (15-py) : py;
            const int rawY = boardY - 16;
            for (int px = 0; px < 16; ++px) {
                const int boardX = sx + px;
                if (boardX < 0 || boardX >= 256) continue;
                // Galaxian line buffer hard clips 17 pixels on the leading edge.
                if ((!flipX && boardX < 17) || (flipX && boardX > 238)) continue;
                const int srcX = fx ? (15-px) : px;
                const u8 pen = spritePixel(code, srcX, srcY);
                if (pen == 0) continue;
                raw_framebuffer_[static_cast<std::size_t>(rawY)*RawWidth + boardX] =
                    palette_[static_cast<std::size_t>(group*4 + pen) & 31u];
            }
        }
    }
}

void FroggerVideo::rotateRawToDisplay() {
    for (int y = 0; y < RawHeight; ++y) {
        for (int x = 0; x < RawWidth; ++x) {
            const int dx = RawHeight - 1 - y;
            const int dy = x;
            framebuffer_[static_cast<std::size_t>(dy)*NativeWidth + dx] =
                raw_framebuffer_[static_cast<std::size_t>(y)*RawWidth + x];
        }
    }
}

} // namespace board_frogger
