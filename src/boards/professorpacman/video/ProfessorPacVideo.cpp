#include "ProfessorPacVideo.h"
#include <algorithm>

namespace board_professorpacman {

ProfessorPacVideo::ProfessorPacVideo()
    : intercept_(0), vispage_(0), readpage_(0), readshift_(0), writepage_(0),
      writemode_(0), writemask_(0), vw_(0),
      framebuffer_(NativeWidth * NativeHeight, 0xff000000u) {
    vram_.fill(0);
    palette_.fill(0);
    palette_rgb_.fill(0xff000000u);
    colormap_.fill(0);
}

void ProfessorPacVideo::reset(bool clearVram) {
    if (clearVram) vram_.fill(0);
    palette_.fill(0);
    palette_rgb_.fill(0xff000000u);
    colormap_.fill(0);
    intercept_ = 0;
    vispage_ = 0;
    readpage_ = 0;
    readshift_ = 0;
    writepage_ = 0;
    writemode_ = 0;
    writemask_ = 0;
    vw_ = 0;
    std::fill(framebuffer_.begin(), framebuffer_.end(), 0xff000000u);
}

void ProfessorPacVideo::pageSelectWrite(u8 data) {
    readpage_ = data & 3;
    writepage_ = (data >> 2) & 3;
    vispage_ = (data >> 4) & 3;
}

void ProfessorPacVideo::screenControlWrite(u8 offset, u8 data) {
    switch (offset) {
        case 0: // red component
            palette_[data >> 4] =
                static_cast<u16>((palette_[data >> 4] & ~0x0f00u) | ((data & 0x0f) << 8));
            refreshPaletteCache(static_cast<u8>(data >> 4));
            break;
        case 1: // green component
            palette_[data >> 4] =
                static_cast<u16>((palette_[data >> 4] & ~0x00f0u) | ((data & 0x0f) << 4));
            refreshPaletteCache(static_cast<u8>(data >> 4));
            break;
        case 2: // blue component
            palette_[data >> 4] =
                static_cast<u16>((palette_[data >> 4] & ~0x000fu) | (data & 0x0f));
            refreshPaletteCache(static_cast<u8>(data >> 4));
            break;
        case 3: // 2bpp -> 4bpp map and collision latch clear
            colormap_[(data >> 4) & 3] = data & 0x0f;
            intercept_ = 0;
            break;
        case 4: // VRAM read half
            vw_ = data & 0x0f;
            readshift_ = static_cast<u8>(2 * ((data >> 4) & 1));
            break;
        case 5: { // pixel write mask + mode
            const u16 n = data & 0x0f;
            writemask_ = static_cast<u16>((n << 12) | (n << 8) | (n << 4) | n);
            writemode_ = (data >> 4) & 3;
            break;
        }
        default:
            break;
    }
}

u8 ProfessorPacVideo::readVram(u16 offset) const {
    const u16 temp = static_cast<u16>(
        vram_[static_cast<std::size_t>(readpage_) * 0x4000u + (offset & 0x3fffu)] >> readshift_);
    return static_cast<u8>(((temp >> 6) & 0xc0) |
                           ((temp >> 4) & 0x30) |
                           ((temp >> 2) & 0x0c) |
                           ((temp >> 0) & 0x03));
}

void ProfessorPacVideo::writeVram(u16 offset, u8 data) {
    const std::size_t index =
        static_cast<std::size_t>(writepage_) * 0x4000u + (offset & 0x3fffu);
    const u16 oldbits = vram_[index];
    const u16 newbits = static_cast<u16>(
        (static_cast<u16>(colormap_[(data >> 6) & 3]) << 12) |
        (static_cast<u16>(colormap_[(data >> 4) & 3]) << 8) |
        (static_cast<u16>(colormap_[(data >> 2) & 3]) << 4) |
        (static_cast<u16>(colormap_[(data >> 0) & 3]) << 0));

    u16 result = 0;
    switch (writemode_) {
        case 0:
            result = newbits;
            break;
        case 1:
            result = static_cast<u16>(newbits ^ oldbits);
            break;
        case 2: // overlay: transparent source color 0 preserves destination
            result  = ((newbits & 0xf000) == 0) ? (oldbits & 0xf000) : (newbits & 0xf000);
            result |= ((newbits & 0x0f00) == 0) ? (oldbits & 0x0f00) : (newbits & 0x0f00);
            result |= ((newbits & 0x00f0) == 0) ? (oldbits & 0x00f0) : (newbits & 0x00f0);
            result |= ((newbits & 0x000f) == 0) ? (oldbits & 0x000f) : (newbits & 0x000f);
            break;
        case 3: // underlay: only draw into destination color 0
            result  = ((oldbits & 0xf000) != 0) ? (oldbits & 0xf000) : (newbits & 0xf000);
            result |= ((oldbits & 0x0f00) != 0) ? (oldbits & 0x0f00) : (newbits & 0x0f00);
            result |= ((oldbits & 0x00f0) != 0) ? (oldbits & 0x00f0) : (newbits & 0x00f0);
            result |= ((oldbits & 0x000f) != 0) ? (oldbits & 0x000f) : (newbits & 0x000f);
            break;
    }

    result = static_cast<u16>((result & writemask_) | (oldbits & ~writemask_));
    vram_[index] = result;

    // Screen-board collision/intercept PLA behavior.
    if (((oldbits & 0xf000) == 0x2000 && (newbits & 0x8000) == 0x8000) ||
        ((oldbits & 0xf000) == 0x3000 && (newbits & 0xc000) == 0x4000) ||
        ((oldbits & 0x0f00) == 0x0200 && (newbits & 0x0800) == 0x0800) ||
        ((oldbits & 0x0f00) == 0x0300 && (newbits & 0x0c00) == 0x0400) ||
        ((oldbits & 0x00f0) == 0x0020 && (newbits & 0x0080) == 0x0080) ||
        ((oldbits & 0x00f0) == 0x0030 && (newbits & 0x00c0) == 0x0040) ||
        ((oldbits & 0x000f) == 0x0002 && (newbits & 0x0008) == 0x0008) ||
        ((oldbits & 0x000f) == 0x0003 && (newbits & 0x000c) == 0x0004))
        intercept_ |= 0x01;

    if (((newbits & 0xf000) != 0 && (oldbits & 0xc000) == 0x4000) ||
        ((newbits & 0x0f00) != 0 && (oldbits & 0x0c00) == 0x0400) ||
        ((newbits & 0x00f0) != 0 && (oldbits & 0x00c0) == 0x0040) ||
        ((newbits & 0x000f) != 0 && (oldbits & 0x000c) == 0x0004))
        intercept_ |= 0x02;

    if (((newbits & 0xf000) != 0 && (oldbits & 0x8000) == 0x8000) ||
        ((newbits & 0x0f00) != 0 && (oldbits & 0x0800) == 0x0800) ||
        ((newbits & 0x00f0) != 0 && (oldbits & 0x0080) == 0x0080) ||
        ((newbits & 0x000f) != 0 && (oldbits & 0x0008) == 0x0008))
        intercept_ |= 0x04;
}

u32 ProfessorPacVideo::rgbFrom12Bit(u16 value) {
    // Exact rounded output of MAME's compute_resistor_weights() +
    // combine_weights() for 6.2k/3k/1.5k/750-ohm inputs with the 1.5k
    // pulldown used by the Professor Pac-Man screen board. Autoscaling makes
    // the 4-bit transfer essentially linear, with code 14 rounding to 239.
    static const u8 component[16] = {
        0, 16, 34, 51, 68, 85, 102, 119,
        136, 153, 170, 187, 204, 221, 239, 255
    };
    const u8 b = component[(value >> 0) & 0x0f];
    const u8 g = component[(value >> 4) & 0x0f];
    const u8 r = component[(value >> 8) & 0x0f];
    return 0xff000000u | (static_cast<u32>(r) << 16) |
           (static_cast<u32>(g) << 8) | b;
}

void ProfessorPacVideo::refreshPaletteCache(u8 index) {
    index &= 0x0f;
    palette_rgb_[index] = rgbFrom12Bit(palette_[index]);
}

void ProfessorPacVideo::renderScanline(int screenY, u8 vblank) {
    if (screenY < 0 || screenY >= NativeHeight) return;

    int effy = screenY - 22;
    if (effy < 0) effy += 262;

    u32* dest = &framebuffer_[static_cast<std::size_t>(screenY) * NativeWidth];

    // MAME's board-space conversion has a 16-pixel left offset and 320 active
    // pixels (80 16-bit words x 4 pixels) inside the 352-pixel visible raster.
    // On active lines only the two 16-pixel borders need clearing; the middle
    // 320 pixels are immediately replaced from screen RAM below.
    if (effy < 0 || effy >= static_cast<int>(vblank)) {
        std::fill(dest, dest + NativeWidth, 0xff000000u);
        return;
    }
    std::fill(dest, dest + 16, 0xff000000u);
    std::fill(dest + 336, dest + NativeWidth, 0xff000000u);

    const std::size_t base =
        static_cast<std::size_t>(vispage_) * 0x4000u +
        static_cast<std::size_t>(effy) * 80u;

    for (int group = 0; group < 80; ++group) {
        const u16 data = vram_[base + static_cast<std::size_t>(group)];
        const int x = 16 + group * 4;
        dest[x + 0] = palette_rgb_[(data >> 12) & 0x0f];
        dest[x + 1] = palette_rgb_[(data >> 8) & 0x0f];
        dest[x + 2] = palette_rgb_[(data >> 4) & 0x0f];
        dest[x + 3] = palette_rgb_[(data >> 0) & 0x0f];
    }
}

void ProfessorPacVideo::finishFrame() {
    // Scanlines are captured progressively by the board scheduler. Nothing
    // needs rotating: Professor Pac-Man is a horizontal ROT0 title.
}

} // namespace board_professorpacman
