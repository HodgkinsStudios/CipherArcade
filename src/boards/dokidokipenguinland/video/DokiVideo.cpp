#include "DokiVideo.h"
#include <algorithm>
#include <cstring>

namespace board_dokidokipenguinland {
namespace {

const u32 kPalette[16] = {
    0x000000, 0x000000, 0x21C842, 0x5EDC78,
    0x5455ED, 0x7D76FC, 0xD4524D, 0x42EBF5,
    0xFC5554, 0xFF7978, 0xD4C154, 0xE6CE80,
    0x21B03B, 0xC95BBA, 0xCCCCCC, 0xFFFFFF
};

const u8 kRegisterMask[8] = {0x03, 0xFB, 0x0F, 0xFF, 0x07, 0x7F, 0x07, 0xFF};

inline u16 wrap14(unsigned v) { return static_cast<u16>(v & 0x3fff); }

} // namespace

DokiVideo::DokiVideo() : framebuffer_(NativeWidth * NativeHeight, 0) { reset(true); }

void DokiVideo::reset(bool clearVram) {
    if (clearVram) vram_.fill(0);
    regs_.fill(0);
    std::fill(framebuffer_.begin(), framebuffer_.end(), 0);
    status_ = 0;
    fifth_sprite_ = 31;
    read_ahead_ = 0;
    control_latch_ = false;
    address_ = 0;
    mode_ = 0;
    name_table_ = color_table_ = pattern_table_ = 0;
    sprite_attr_table_ = sprite_pattern_table_ = 0;
    color_mask_ = pattern_mask_ = 0x3fff;
}

u32 DokiVideo::pen(unsigned index) const { return kPalette[index & 15]; }

u8 DokiVideo::readData() {
    const u8 value = read_ahead_;
    read_ahead_ = vram_[address_ & 0x3fff];
    address_ = wrap14(address_ + 1);
    control_latch_ = false;
    return value;
}

u8 DokiVideo::readStatus() {
    const u8 value = status_;
    status_ = fifth_sprite_ & 0x1f;
    control_latch_ = false;
    return value;
}

void DokiVideo::writeData(u8 value) {
    vram_[address_ & 0x3fff] = value;
    address_ = wrap14(address_ + 1);
    read_ahead_ = value;
    control_latch_ = false;
}

void DokiVideo::writeControl(u8 value) {
    if (!control_latch_) {
        address_ = static_cast<u16>((address_ & 0x3f00) | value);
        control_latch_ = true;
        return;
    }

    address_ = wrap14((static_cast<unsigned>(value) << 8) | (address_ & 0xff));
    if (value & 0x80) {
        writeRegister(value & 7, static_cast<u8>(address_ & 0xff));
    } else if ((value & 0x40) == 0) {
        // Read-address setup performs the TMS9928A's hidden prefetch.
        read_ahead_ = vram_[address_];
        address_ = wrap14(address_ + 1);
    }
    control_latch_ = false;
}

void DokiVideo::writeRegister(unsigned reg, u8 value) {
    if (reg >= 8) return;
    regs_[reg] = value & kRegisterMask[reg];
    recalcModeAndTables();
}

void DokiVideo::recalcModeAndTables() {
    mode_ = (regs_[0] & 0x02) | ((regs_[1] & 0x10) >> 4) | ((regs_[1] & 0x08) >> 1);
    name_table_ = wrap14(static_cast<unsigned>(regs_[2]) * 0x400u);
    sprite_attr_table_ = wrap14(static_cast<unsigned>(regs_[5]) * 0x80u);
    sprite_pattern_table_ = wrap14(static_cast<unsigned>(regs_[6]) * 0x800u);

    if (regs_[0] & 0x02) {
        color_table_ = wrap14((regs_[3] & 0x80u) * 64u);
        pattern_table_ = wrap14((regs_[4] & 0x04u) * 2048u);
        color_mask_ = static_cast<u16>(((regs_[3] & 0x7fu) << 3) | 7u);
        pattern_mask_ = static_cast<u16>(((regs_[4] & 3u) << 8) | (color_mask_ & 0xffu));
    } else {
        color_table_ = wrap14(static_cast<unsigned>(regs_[3]) * 64u);
        pattern_table_ = wrap14(static_cast<unsigned>(regs_[4]) * 2048u);
        color_mask_ = pattern_mask_ = 0x3fff;
    }
}

void DokiVideo::scanline(unsigned rawLine) {
    // The 9928A raises VBlank immediately after the active picture, at its
    // documented display-start phase on raw NTSC line 233.
    if (rawLine == DokiTiming::VdpVblankSetLine) status_ |= 0x80;

    if (rawLine < DokiTiming::VisibleRawVStart ||
        rawLine >= DokiTiming::VisibleRawVStart + DokiTiming::VisibleHeight) return;

    const int outY = static_cast<int>(rawLine - DokiTiming::VisibleRawVStart);
    u32* row = &framebuffer_[static_cast<std::size_t>(outY) * NativeWidth];
    std::fill(row, row + NativeWidth, backdrop());

    const int activeY = static_cast<int>(rawLine) - static_cast<int>(DokiTiming::VdpVerticalDisplayStart);
    if (activeY < 0 || activeY >= 192 || (regs_[1] & 0x40) == 0) return;

    renderActiveLine(activeY, row + 12);
    renderSprites(activeY, row + 12);
}

void DokiVideo::renderActiveLine(int y, u32* dst) {
    const unsigned back = regs_[7] & 15;
    auto color = [&](unsigned index) { return pen(index ? index : back); };

    switch (mode_) {
        case 0: { // Graphics I
            u16 name = wrap14(name_table_ + ((y & 0xf8) << 2));
            for (int x = 0; x < 256; x += 8, name = wrap14(name + 1)) {
                const u8 code = vram_[name];
                u8 bits = vram_[wrap14(pattern_table_ + code * 8u + (y & 7))];
                const u8 attr = vram_[wrap14(color_table_ + (code >> 3))];
                const u32 fg = color(attr >> 4), bg = color(attr & 15);
                for (int i = 0; i < 8; ++i, bits <<= 1) dst[x+i] = (bits & 0x80) ? fg : bg;
            }
            break;
        }
        case 1:
        case 3: { // Text and the Graphics-II text variation
            std::fill(dst, dst + 256, pen(back));
            u16 name = wrap14(name_table_ + (y >> 3) * 40u);
            const u32 fg = color(regs_[7] >> 4), bg = pen(back);
            for (int n = 0; n < 40; ++n, name = wrap14(name + 1)) {
                unsigned code = vram_[name];
                if (mode_ == 3) code = (code + ((y >> 6) << 8)) & pattern_mask_;
                u8 bits = vram_[wrap14(pattern_table_ + code * 8u + (y & 7))];
                const int x = 6 + n * 6;
                for (int i = 0; i < 6; ++i, bits <<= 1) dst[x+i] = (bits & 0x80) ? fg : bg;
            }
            break;
        }
        case 2: { // Graphics II
            u16 name = wrap14(name_table_ + (y >> 3) * 32u);
            for (int x = 0; x < 256; x += 8, name = wrap14(name + 1)) {
                const unsigned code = vram_[name] + ((y >> 6) << 8);
                u8 bits = vram_[wrap14(pattern_table_ + ((code & pattern_mask_) << 3) + (y & 7))];
                const u8 attr = vram_[wrap14(color_table_ + ((code & color_mask_) << 3) + (y & 7))];
                const u32 fg = color(attr >> 4), bg = color(attr & 15);
                for (int i = 0; i < 8; ++i, bits <<= 1) dst[x+i] = (bits & 0x80) ? fg : bg;
            }
            break;
        }
        case 4: { // Multicolor
            u16 name = wrap14(name_table_ + (y >> 3) * 32u);
            for (int x = 0; x < 256; x += 8, name = wrap14(name + 1)) {
                const u8 code = vram_[name];
                const u8 attr = vram_[wrap14(pattern_table_ + code * 8u + ((y >> 2) & 7))];
                const u32 left = color(attr >> 4), right = color(attr & 15);
                for (int i = 0; i < 4; ++i) dst[x+i] = left;
                for (int i = 4; i < 8; ++i) dst[x+i] = right;
            }
            break;
        }
        case 6: { // Graphics-II multicolor variation
            u16 name = wrap14(name_table_ + (y >> 3) * 32u);
            for (int x = 0; x < 256; x += 8, name = wrap14(name + 1)) {
                const unsigned code = vram_[name];
                const unsigned mixed = (code + ((y >> 2) & 7) + ((y >> 6) << 8)) & pattern_mask_;
                const u8 attr = vram_[wrap14(pattern_table_ + (mixed << 3))];
                const u32 left = color(attr >> 4), right = color(attr & 15);
                for (int i = 0; i < 4; ++i) dst[x+i] = left;
                for (int i = 4; i < 8; ++i) dst[x+i] = right;
            }
            break;
        }
        case 5:
        case 7:
        default: {
            const u32 fg = color(regs_[7] >> 4), bg = pen(back);
            std::fill(dst, dst + 256, bg);
            for (int x = 6; x < 246; x += 6) {
                dst[x+0] = dst[x+1] = dst[x+2] = dst[x+3] = fg;
                dst[x+4] = dst[x+5] = bg;
            }
            break;
        }
    }
}

void DokiVideo::renderSprites(int y, u32* dst) {
    if ((regs_[1] & 0x50) != 0x40) {
        fifth_sprite_ = 31;
        return;
    }

    const int spriteSize = (regs_[1] & 0x02) ? 16 : 8;
    const bool magnify = (regs_[1] & 0x01) != 0;
    const int spriteHeight = spriteSize * (magnify ? 2 : 1);
    bool occupied[256] = {};
    bool colored[256] = {};
    int spritesOnLine = 0;
    bool fifth = false;

    for (int index = 0; index < 32; ++index) {
        const u16 a = wrap14(sprite_attr_table_ + index * 4u);
        int sy = vram_[a];
        fifth_sprite_ = static_cast<u8>(index);
        if (sy == 208) break;
        if (sy > 0xe0) sy -= 256;
        ++sy;
        if (y < sy || y >= sy + spriteHeight) continue;

        ++spritesOnLine;
        if (spritesOnLine == 5) { fifth = true; break; }

        int sx = vram_[wrap14(a + 1)];
        u8 code = vram_[wrap14(a + 2)];
        u8 attr = vram_[wrap14(a + 3)];
        if (attr & 0x80) sx -= 32;
        const unsigned colorIndex = attr & 0x0f;
        unsigned pat = sprite_pattern_table_ + ((spriteSize == 16 ? (code & ~3u) : code) * 8u);
        const int sourceRow = magnify ? ((y - sy) >> 1) : (y - sy);
        pat += static_cast<unsigned>(sourceRow & 0x0f);

        for (int half = 0; half < spriteSize; half += 8) {
            u8 bits = vram_[wrap14(pat + (half ? 16u : 0u))];
            for (int bit = 0; bit < 8; ++bit, bits <<= 1) {
                if ((bits & 0x80) == 0) continue;
                const int px0 = sx + half * (magnify ? 2 : 1) + bit * (magnify ? 2 : 1);
                const int reps = magnify ? 2 : 1;
                for (int r = 0; r < reps; ++r) {
                    const int px = px0 + r;
                    if (px < 0 || px >= 256) continue;
                    if (occupied[px]) status_ |= 0x20;
                    occupied[px] = true;
                    if (colorIndex != 0 && !colored[px]) {
                        dst[px] = pen(colorIndex);
                        colored[px] = true;
                    }
                }
            }
        }
    }

    if ((status_ & 0x40) == 0) {
        status_ = static_cast<u8>((status_ & 0xe0) | (fifth_sprite_ & 0x1f));
        if (fifth && (status_ & 0x80) == 0) status_ |= 0x40;
    }
}

} // namespace board_dokidokipenguinland
