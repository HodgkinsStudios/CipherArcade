#include "PacmanVideo.h"
#include <algorithm>

namespace pacplus_core {

namespace {
u8 bitAt(const std::vector<u8>& data, std::size_t baseByte, int bitOffset) {
    const std::size_t byteIndex = baseByte + static_cast<std::size_t>(bitOffset >> 3);
    if (byteIndex >= data.size()) return 0;
    const int bit = bitOffset & 7;
    return (data[byteIndex] & static_cast<u8>(0x80u >> bit)) ? 1 : 0;
}

u32 argb(u8 r, u8 g, u8 b) {
    return 0xFF000000u | (static_cast<u32>(r) << 16) |
           (static_cast<u32>(g) << 8) | static_cast<u32>(b);
}
}

PacmanVideo::PacmanVideo()
    : flip_screen_(false), dirty_(true),
      raw_framebuffer_(RawWidth * RawHeight, 0xFF000000u),
      framebuffer_(NativeWidth * NativeHeight, 0xFF000000u) {
    decoded_chars_.fill(0);
    decoded_sprites_.fill(0);
    pen_colors_.fill(0xFF000000u);
    pen_opaque_.fill(0);
    reset();
}

void PacmanVideo::reset() {
    flip_screen_ = false;
    dirty_ = true;
    std::fill(raw_framebuffer_.begin(), raw_framebuffer_.end(), 0xFF000000u);
    std::fill(framebuffer_.begin(), framebuffer_.end(), 0xFF000000u);
    indirect_palette_.fill(0xFF000000u);
    for (std::size_t i = 0; i < sprites_.size(); ++i) {
        sprites_[i].code = 0;
        sprites_[i].color = 0;
        sprites_[i].x = 0;
        sprites_[i].y = 0;
        sprites_[i].flip_x = false;
        sprites_[i].flip_y = false;
    }
    rebuildPalette();
    rebuildColorLUT();
}

PacmanVideoStateSnapshot PacmanVideo::captureState() const {
    PacmanVideoStateSnapshot s;
    s.flip_screen = flip_screen_;
    s.dirty = dirty_;
    s.raw_framebuffer = raw_framebuffer_;
    s.framebuffer = framebuffer_;
    s.indirect_palette = indirect_palette_;
    s.sprites = sprites_;
    return s;
}

bool PacmanVideo::restoreState(const PacmanVideoStateSnapshot& s) {
    if (s.raw_framebuffer.size() != raw_framebuffer_.size() ||
        s.framebuffer.size() != framebuffer_.size()) return false;
    flip_screen_ = s.flip_screen;
    dirty_ = s.dirty;
    raw_framebuffer_ = s.raw_framebuffer;
    framebuffer_ = s.framebuffer;
    indirect_palette_ = s.indirect_palette;
    sprites_ = s.sprites;
    return true;
}

void PacmanVideo::setGraphicsROM(const std::vector<u8>& data) {
    gfx_rom_ = data;
    rebuildDecodedGraphics();
    dirty_ = true;
}
void PacmanVideo::setColorPROM(const std::vector<u8>& data) {
    color_prom_ = data;
    rebuildColorLUT();
    dirty_ = true;
}
void PacmanVideo::setPalettePROM(const std::vector<u8>& data) {
    palette_prom_ = data;
    rebuildPalette();
    rebuildColorLUT();
    dirty_ = true;
}

void PacmanVideo::rebuildPalette() {
    indirect_palette_.fill(0xFF000000u);
    if (palette_prom_.size() < 32) return;
    for (int i = 0; i < 32; ++i) {
        const u8 p = palette_prom_[static_cast<std::size_t>(i)];
        // Equivalent resistor weights for the original 1k/470/220 ohm network.
        const int r = 0x21 * ((p >> 0) & 1) + 0x47 * ((p >> 1) & 1) + 0x97 * ((p >> 2) & 1);
        const int g = 0x21 * ((p >> 3) & 1) + 0x47 * ((p >> 4) & 1) + 0x97 * ((p >> 5) & 1);
        const int b = 0x51 * ((p >> 6) & 1) + 0xAE * ((p >> 7) & 1);
        indirect_palette_[static_cast<std::size_t>(i)] = argb(static_cast<u8>(r), static_cast<u8>(g), static_cast<u8>(b));
    }
}

void PacmanVideo::rebuildDecodedGraphics() {
    decoded_chars_.fill(0);
    decoded_sprites_.fill(0);
    if (gfx_rom_.size() < 0x2000) return;

    static const int charXoff[8] = {64,65,66,67,0,1,2,3};
    for (int code = 0; code < 256; ++code) {
        const int base = code * 16 * 8;
        u8* out = &decoded_chars_[static_cast<std::size_t>(code) * 64u];
        for (int y = 0; y < 8; ++y) {
            for (int x = 0; x < 8; ++x) {
                const int p0 = base + y * 8 + charXoff[x];
                const int p1 = p0 + 4;
                out[y * 8 + x] = static_cast<u8>((bitAt(gfx_rom_, 0, p0) << 1) |
                                                  bitAt(gfx_rom_, 0, p1));
            }
        }
    }

    static const int spriteXoff[16] = {
        64,65,66,67, 128,129,130,131,
        192,193,194,195, 0,1,2,3
    };
    for (int code = 0; code < 64; ++code) {
        const int base = code * 64 * 8;
        u8* out = &decoded_sprites_[static_cast<std::size_t>(code) * 256u];
        for (int y = 0; y < 16; ++y) {
            const int yoff = y < 8 ? y * 8 : 32 * 8 + (y - 8) * 8;
            for (int x = 0; x < 16; ++x) {
                const int p0 = base + yoff + spriteXoff[x];
                const int p1 = p0 + 4;
                out[y * 16 + x] = static_cast<u8>((bitAt(gfx_rom_, 0x1000, p0) << 1) |
                                                   bitAt(gfx_rom_, 0x1000, p1));
            }
        }
    }
}

void PacmanVideo::rebuildColorLUT() {
    pen_colors_.fill(0xFF000000u);
    pen_opaque_.fill(0);
    if (color_prom_.size() < 0x100) return;
    for (int color = 0; color < 32; ++color) {
        for (int pixel = 0; pixel < 4; ++pixel) {
            const unsigned pen = (static_cast<unsigned>(color) << 2) |
                                 static_cast<unsigned>(pixel);
            const u8 indirect = static_cast<u8>(color_prom_[pen] & 0x0F);
            const std::size_t slot = static_cast<std::size_t>(color * 4 + pixel);
            pen_colors_[slot] = indirect_palette_[indirect];
            pen_opaque_[slot] = indirect != 0 ? 1 : 0;
        }
    }
}

int PacmanVideo::tileIndexFor(int col, int row) {
    int r = row + 2;
    int c = col - 2;
    int index;
    if (c & 0x20) index = r + ((c & 0x1F) << 5);
    else index = c + (r << 5);
    return index & 0x3FF;
}

u8 PacmanVideo::charPixel(u8 code, int x, int y) const {
    if (gfx_rom_.size() < 0x1000 || x < 0 || x >= 8 || y < 0 || y >= 8) return 0;
    return decoded_chars_[static_cast<std::size_t>(code) * 64u +
                          static_cast<std::size_t>(y * 8 + x)];
}

u8 PacmanVideo::spritePixel(u8 code, int x, int y) const {
    if (gfx_rom_.size() < 0x2000 || x < 0 || x >= 16 || y < 0 || y >= 16) return 0;
    return decoded_sprites_[static_cast<std::size_t>(code & 0x3F) * 256u +
                            static_cast<std::size_t>(y * 16 + x)];
}

u32 PacmanVideo::lookupColor(u8 color, u8 pixel) const {
    if (color_prom_.size() < 0x100) return 0xFF000000u;
    const unsigned pen = ((static_cast<unsigned>(color) & 0x3F) << 2) | (pixel & 3);
    const u8 indirect = static_cast<u8>(color_prom_[pen & 0xFF] & 0x0F);
    return indirect_palette_[indirect];
}

bool PacmanVideo::spritePixelTransparent(u8 color, u8 pixel) const {
    if (color_prom_.size() < 0x100) return pixel == 0;
    const unsigned pen = ((static_cast<unsigned>(color) & 0x3F) << 2) | (pixel & 3);
    return (color_prom_[pen & 0xFF] & 0x0F) == 0;
}

void PacmanVideo::putRawPixel(int x, int y, u32 color) {
    if (x < 0 || x >= RawWidth || y < 0 || y >= RawHeight) return;
    raw_framebuffer_[static_cast<std::size_t>(y) * RawWidth + static_cast<std::size_t>(x)] = color;
}

void PacmanVideo::drawTile(int col, int row, u8 code, u8 color) {
    for (int py = 0; py < 8; ++py) {
        for (int px = 0; px < 8; ++px) {
            int dx = col * 8 + px;
            int dy = row * 8 + py;
            // TILEMAP_FLIPX|TILEMAP_FLIPY is a global pixel-coordinate
            // transform. Mirroring the destination already reverses each
            // tile's pixels; reversing the source too would cancel the flip.
            if (flip_screen_) {
                dx = RawWidth - 1 - dx;
                dy = RawHeight - 1 - dy;
            }
            putRawPixel(dx, dy, lookupColor(static_cast<u8>(color & 0x1F), charPixel(code, px, py)));
        }
    }
}

void PacmanVideo::drawSprite(int slot, const std::array<u8, 0x10>& spriteRam,
                             const std::array<u8, 0x10>& spriteCoords, bool firstGroup) {
    const int offs = slot * 2;
    const u8 attr = spriteRam[static_cast<std::size_t>(offs)];
    const u8 color = static_cast<u8>(spriteRam[static_cast<std::size_t>(offs + 1)] & 0x1F);
    const u8 code = static_cast<u8>(attr >> 2);
    const bool fx = (attr & 0x01) != 0;
    const bool fy = (attr & 0x02) != 0;
    const int sx = 272 - static_cast<int>(spriteCoords[static_cast<std::size_t>(offs + 1)]);
    int sy = static_cast<int>(spriteCoords[static_cast<std::size_t>(offs)]) - 31;
    if (firstGroup) sy += 1; // original Pac-Man positioning compensation used by MAME

    SpriteState& state = sprites_[static_cast<std::size_t>(slot)];
    state.code = code;
    state.color = color;
    state.x = sx;
    state.y = sy;
    state.flip_x = fx;
    state.flip_y = fy;

    const int origins[2] = {sx, sx - 256};
    for (int wrap = 0; wrap < 2; ++wrap) {
        const int ox = origins[wrap];
        for (int py = 0; py < 16; ++py) {
            const int ry = sy + py;
            if (ry < 0 || ry >= RawHeight) continue;
            for (int px = 0; px < 16; ++px) {
                const int rx = ox + px;
                // Original Pac-Man sprite clip window: x=16..271, y=0..223.
                if (rx < 16 || rx > 271) continue;
                const int sampleX = fx ? (15 - px) : px;
                const int sampleY = fy ? (15 - py) : py;
                const u8 pix = spritePixel(code, sampleX, sampleY);
                if (!spritePixelTransparent(color, pix)) putRawPixel(rx, ry, lookupColor(color, pix));
            }
        }
    }
}


void PacmanVideo::drawSpriteScanline(int slot, int rawY,
                                     const std::array<u8, 0x10>& spriteRam,
                                     const std::array<u8, 0x10>& spriteCoords, bool firstGroup) {
    const int offs = slot * 2;
    const u8 attr = spriteRam[static_cast<std::size_t>(offs)];
    const u8 color = static_cast<u8>(spriteRam[static_cast<std::size_t>(offs + 1)] & 0x1F);
    const u8 code = static_cast<u8>(attr >> 2);
    const bool fx = (attr & 0x01) != 0;
    const bool fy = (attr & 0x02) != 0;
    const int sx = 272 - static_cast<int>(spriteCoords[static_cast<std::size_t>(offs + 1)]);
    int sy = static_cast<int>(spriteCoords[static_cast<std::size_t>(offs)]) - 31;
    if (firstGroup) sy += 1;

    SpriteState& state = sprites_[static_cast<std::size_t>(slot)];
    state.code = code;
    state.color = color;
    state.x = sx;
    state.y = sy;
    state.flip_x = fx;
    state.flip_y = fy;

    const int py = rawY - sy;
    if (py < 0 || py >= 16) return;
    const int sampleY = fy ? (15 - py) : py;
    const u8* spriteLine = &decoded_sprites_[static_cast<std::size_t>(code & 0x3F) * 256u +
                                             static_cast<std::size_t>(sampleY * 16)];
    const u32* colors = &pen_colors_[static_cast<std::size_t>(color) * 4u];
    const u8* opaque = &pen_opaque_[static_cast<std::size_t>(color) * 4u];
    u32* dst = &raw_framebuffer_[static_cast<std::size_t>(rawY) * RawWidth];
    const int origins[2] = {sx, sx - 256};
    for (int wrap = 0; wrap < 2; ++wrap) {
        const int ox = origins[wrap];

        // Intersect the 16-pixel sprite span with Pac-Man's hardware sprite
        // clip window once, rather than checking the clip bounds per pixel.
        // This also makes the normally off-screen wraparound copy nearly free.
        const int firstPx = std::max(0, 16 - ox);
        const int endPx = std::min(16, 272 - ox); // exclusive; max visible x is 271
        if (firstPx >= endPx) continue;

        if (!fx) {
            for (int px = firstPx; px < endPx; ++px) {
                const u8 pix = spriteLine[px];
                if (opaque[pix]) dst[ox + px] = colors[pix];
            }
        } else {
            for (int px = firstPx; px < endPx; ++px) {
                const u8 pix = spriteLine[15 - px];
                if (opaque[pix]) dst[ox + px] = colors[pix];
            }
        }
    }
}

void PacmanVideo::rotateRawToDisplay() {
    // MAME declares the Pac-Man monitor as ROT90. Clockwise rotation turns
    // the raw 288x224 raster into the cabinet's 224x288 visible orientation.
    // A blocked transpose keeps both the source and destination working sets
    // cache-friendly while preserving the exact pixel mapping:
    //   dst[x][223-y] = src[y][x].
    static const int Block = 16; // both 288 and 224 are exact multiples of 16
    for (int x0 = 0; x0 < RawWidth; x0 += Block) {
        for (int y0 = 0; y0 < RawHeight; y0 += Block) {
            const int yEnd = y0 + Block;
            for (int x = x0; x < x0 + Block; ++x) {
                u32* dst = &framebuffer_[static_cast<std::size_t>(x) * NativeWidth +
                                         static_cast<std::size_t>(RawHeight - yEnd)];
                for (int y = yEnd - 1; y >= y0; --y) {
                    *dst++ = raw_framebuffer_[static_cast<std::size_t>(y) * RawWidth +
                                              static_cast<std::size_t>(x)];
                }
            }
        }
    }
}

void PacmanVideo::renderScanline(int rawY,
                                 const std::array<u8, 0x400>& videoRam,
                                 const std::array<u8, 0x400>& colorRam,
                                 const std::array<u8, 0x10>& spriteRam,
                                 const std::array<u8, 0x10>& spriteCoords) {
    if (rawY < 0 || rawY >= RawHeight) return;

    // Snapshot the tile generator at this scanline boundary. Global tilemap
    // flip is an inverse destination-coordinate transform; source glyph pixels
    // are not independently reversed.
    const int logicalY = flip_screen_ ? (RawHeight - 1 - rawY) : rawY;
    const int row = logicalY >> 3;
    const int py = logicalY & 7;
    u32* dst = &raw_framebuffer_[static_cast<std::size_t>(rawY) * RawWidth];
    for (int blockX = 0; blockX < RawWidth; blockX += 8) {
        const int rawCol = blockX >> 3;
        const int col = flip_screen_ ? ((RawWidth / 8 - 1) - rawCol) : rawCol;
        const int index = tileIndexFor(col, row);
        const u8 code = videoRam[static_cast<std::size_t>(index)];
        const u8 color = static_cast<u8>(colorRam[static_cast<std::size_t>(index)] & 0x1F);
        const u8* pixels = &decoded_chars_[static_cast<std::size_t>(code) * 64u +
                                           static_cast<std::size_t>(py * 8)];
        const u32* colors = &pen_colors_[static_cast<std::size_t>(color) * 4u];
        if (!flip_screen_) {
            dst[blockX + 0] = colors[pixels[0]];
            dst[blockX + 1] = colors[pixels[1]];
            dst[blockX + 2] = colors[pixels[2]];
            dst[blockX + 3] = colors[pixels[3]];
            dst[blockX + 4] = colors[pixels[4]];
            dst[blockX + 5] = colors[pixels[5]];
            dst[blockX + 6] = colors[pixels[6]];
            dst[blockX + 7] = colors[pixels[7]];
        } else {
            dst[blockX + 0] = colors[pixels[7]];
            dst[blockX + 1] = colors[pixels[6]];
            dst[blockX + 2] = colors[pixels[5]];
            dst[blockX + 3] = colors[pixels[4]];
            dst[blockX + 4] = colors[pixels[3]];
            dst[blockX + 5] = colors[pixels[2]];
            dst[blockX + 6] = colors[pixels[1]];
            dst[blockX + 7] = colors[pixels[0]];
        }
    }

    // Sprite evaluation/priority follows the original driver's hardware order.
    for (int slot = 7; slot >= 3; --slot) drawSpriteScanline(slot, rawY, spriteRam, spriteCoords, false);
    for (int slot = 2; slot >= 0; --slot) drawSpriteScanline(slot, rawY, spriteRam, spriteCoords, true);
    dirty_ = true;
}

void PacmanVideo::finishFrame() {
    rotateRawToDisplay();
    dirty_ = false;
}

void PacmanVideo::render(const std::array<u8, 0x400>& videoRam,
                         const std::array<u8, 0x400>& colorRam,
                         const std::array<u8, 0x10>& spriteRam,
                         const std::array<u8, 0x10>& spriteCoords) {
    for (int y = 0; y < RawHeight; ++y)
        renderScanline(y, videoRam, colorRam, spriteRam, spriteCoords);
    finishFrame();
}

} // namespace pacplus_core
