#pragma once
#include "../core/Types.h"
#include <array>
#include <vector>

namespace board_qix {

class QixVideo {
public:
    static const int NativeWidth = 256;
    static const int NativeHeight = 256;
    static const int RawWidth = 256;
    static const int RawHeight = 256;

    QixVideo();
    void reset();

    void writePalette(int offset, u8 value);
    u8 readPalette(int offset) const { return palette_ram_[offset & 0x3ff]; }
    void setPaletteBank(u8 value) { palette_bank_ = value & 3; }
    u8 paletteBank() const { return palette_bank_; }

    void setFlip(bool value) { flip_ = value; }
    bool flip() const { return flip_; }

    void setCRTCAddress(u8 address) { crtc_index_ = address & 0x1f; }
    void writeCRTC(u8 value);
    u8 readCRTC() const;
    bool selectedCRTCWriteWouldChange(u8 value) const;
    u8 crtcRegister(unsigned index) const { return crtc_[index & 0x1f]; }

    // Qix is raster-sensitive.  MAME updates the screen through the current
    // scanline before visible VRAM/palette/bank changes.  These methods keep
    // the same invariant without doing per-pixel timing in the CPU core.
    void beginFrame();
    void updatePartial(int rasterLine, const std::array<u8, 65536>& vram);
    void finishFrame(const std::array<u8, 65536>& vram);

    bool displayEnabledForRaster(int rasterLine) const;
    bool vsyncForRaster(int rasterLine) const;
    u8 scanlineLatchForRaster(int rasterLine) const;

    const std::vector<u32>& framebuffer() const { return framebuffer_; }

    // Exposed for the built-in validation path.  This is the original Qix
    // R2G2B2I2 resistor/intensity conversion, not an approximate RGB cube.
    static u32 decodeColor(u8 raw);

private:
    std::array<u8, 1024> palette_ram_;
    std::array<u32, 1024> colors_;
    std::array<u8, 32> crtc_;
    u8 palette_bank_;
    u8 crtc_index_;
    bool flip_;
    int last_rendered_line_;
    std::vector<u32> framebuffer_;

    static u8 maskedCRTCWriteValue(u8 index, u8 value, bool& writable);
    int characterHeight() const;
    int horizontalDisplayedPixels() const;
    int verticalDisplayedPixels() const;
    u16 startAddress() const;
    u16 rowMemoryAddress(int rasterLine) const;
    void renderRawLine(int rasterLine, const std::array<u8, 65536>& vram);
};

} // namespace board_qix
