#include "QixVideo.h"
#include <algorithm>

namespace board_qix {

QixVideo::QixVideo()
    : palette_bank_(0), crtc_index_(0), flip_(false), last_rendered_line_(-1),
      framebuffer_(65536, 0xff000000u) {
    reset();
}

void QixVideo::reset() {
    palette_ram_.fill(0);
    colors_.fill(0xff000000u);
    crtc_.fill(0);
    palette_bank_ = 0;
    crtc_index_ = 0;
    flip_ = false;
    last_rendered_line_ = -1;
    std::fill(framebuffer_.begin(), framebuffer_.end(), 0xff000000u);
}

u32 QixVideo::decodeColor(u8 raw) {
    // Taito Qix palette RAM is RRGGBBII.  The common intensity bits feed all
    // three channels through the board resistor network.  These values match
    // the measured/validated conversion used by MAME's Qix driver.
    static const u8 table[16] = {
        0x00, 0x12, 0x24, 0x49,
        0x12, 0x24, 0x49, 0x92,
        0x5b, 0x6d, 0x92, 0xdb,
        0x7f, 0x91, 0xb6, 0xff
    };

    const int intensity = raw & 0x03;
    const u8 r = table[((((raw >> 6) & 3) << 2) | intensity)];
    const u8 g = table[((((raw >> 4) & 3) << 2) | intensity)];
    const u8 b = table[((((raw >> 2) & 3) << 2) | intensity)];
    return 0xff000000u | (u32(r) << 16) | (u32(g) << 8) | u32(b);
}

void QixVideo::writePalette(int offset, u8 value) {
    offset &= 0x3ff;
    palette_ram_[offset] = value;
    colors_[offset] = decodeColor(value);
}

u8 QixVideo::maskedCRTCWriteValue(u8 index, u8 value, bool& writable) {
    writable = true;
    switch (index & 0x1f) {
        case 0x04: case 0x06: case 0x07: value &= 0x7f; break;
        case 0x05: case 0x09: case 0x0b: value &= 0x1f; break;
        case 0x0a: value &= 0x7f; break;
        case 0x0c: case 0x0e: value &= 0x3f; break;
        case 0x10: case 0x11:
            writable = false; // light-pen registers are read-only
            break;
        default: break;
    }
    return value;
}

bool QixVideo::selectedCRTCWriteWouldChange(u8 value) const {
    bool writable = false;
    const u8 masked = maskedCRTCWriteValue(crtc_index_, value, writable);
    return writable && crtc_[crtc_index_] != masked;
}

void QixVideo::writeCRTC(u8 value) {
    // Plain MC6845 register widths.  Keeping the write-only register image is
    // useful for the Qix renderer, but electrically unused high bits do not
    // become state in the controller.
    bool writable = false;
    value = maskedCRTCWriteValue(crtc_index_, value, writable);
    if (writable) crtc_[crtc_index_] = value;
}

u8 QixVideo::readCRTC() const {
    // On the MC6845 used by Qix, ordinary timing/start-address registers are
    // write-only.  Cursor address is readable; light-pen state is not modeled
    // by Qix and remains zero.
    switch (crtc_index_) {
        case 0x0e: return crtc_[0x0e];
        case 0x0f: return crtc_[0x0f];
        case 0x10: case 0x11: return 0;
        default: return 0;
    }
}

int QixVideo::characterHeight() const {
    return int(crtc_[9] & 0x1f) + 1;
}

int QixVideo::horizontalDisplayedPixels() const {
    return std::min(256, int(crtc_[1]) * 8);
}

int QixVideo::verticalDisplayedPixels() const {
    return std::min(256, int(crtc_[6]) * characterHeight());
}

u16 QixVideo::startAddress() const {
    return u16(((u16(crtc_[12]) & 0x3f) << 8) | crtc_[13]);
}

u16 QixVideo::rowMemoryAddress(int rasterLine) const {
    const int charHeight = characterHeight();
    if (charHeight <= 0) return startAddress();
    const unsigned row = unsigned(std::max(0, rasterLine) / charHeight);
    return u16((startAddress() + row * unsigned(crtc_[1])) & 0x3fff);
}

bool QixVideo::displayEnabledForRaster(int rasterLine) const {
    return rasterLine >= 0 && rasterLine < verticalDisplayedPixels() &&
           horizontalDisplayedPixels() > 0;
}

bool QixVideo::vsyncForRaster(int rasterLine) const {
    // The original MC6845 used on Qix has a fixed 16-scanline vertical sync
    // pulse.  R7 supplies the character-row start position.
    const int start = int(crtc_[7]) * characterHeight();
    return rasterLine >= start && rasterLine < start + 16;
}

u8 QixVideo::scanlineLatchForRaster(int rasterLine) const {
    if (rasterLine < 0) return 0;
    const int charHeight = characterHeight();
    const u8 ra = u8(rasterLine % charHeight);
    const u16 ma = rowMemoryAddress(rasterLine);
    // Qix wires RA0-2 -> D0-2 and MA5-9 -> D3-7 on the scanline latch.
    return u8(((ma >> 2) & 0xf8) | (ra & 0x07));
}

void QixVideo::beginFrame() {
    last_rendered_line_ = -1;
}

void QixVideo::renderRawLine(int rasterLine, const std::array<u8, 65536>& vram) {
    if (rasterLine < 0 || rasterLine >= 256) return;

    const int visibleX = horizontalDisplayedPixels();
    const bool display = displayEnabledForRaster(rasterLine);
    const u32* pens = &colors_[unsigned(palette_bank_) << 8];
    const u16 ma = rowMemoryAddress(rasterLine);
    const int charHeight = characterHeight();
    const u8 ra = u8(rasterLine % charHeight);
    const u16 base = u16(((u32(ma) << 6) & 0xf800u) | ((u32(ra) << 8) & 0x0700u));
    const u16 flipXor = flip_ ? 0xffffu : 0x0000u;

    // The game is declared ROT270.  A raw Qix scanline therefore becomes one
    // vertical column in the frontend's 256x256 native framebuffer.
    const int dstX = rasterLine;
    for (int x = 0; x < 256; ++x) {
        u32 pixel = 0xff000000u;
        if (display && x < visibleX)
            pixel = pens[vram[u16(base + x) ^ flipXor]];
        const int dstY = 255 - x;
        framebuffer_[dstY * 256 + dstX] = pixel;
    }
}

void QixVideo::updatePartial(int rasterLine, const std::array<u8, 65536>& vram) {
    const int last = std::max(-1, std::min(255, rasterLine));
    for (int y = last_rendered_line_ + 1; y <= last; ++y)
        renderRawLine(y, vram);
    if (last > last_rendered_line_)
        last_rendered_line_ = last;
}

void QixVideo::finishFrame(const std::array<u8, 65536>& vram) {
    updatePartial(255, vram);
}

} // namespace board_qix
