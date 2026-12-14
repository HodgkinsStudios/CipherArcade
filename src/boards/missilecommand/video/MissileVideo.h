#pragma once
#include "../core/Types.h"
#include "../core/Timing.h"
#include <array>
#include <vector>

namespace board_missilecommand {

class MissileVideo {
public:
    static const int NativeWidth = MissileTiming::NativeWidth;
    static const int NativeHeight = MissileTiming::NativeHeight;

    MissileVideo();
    void reset();
    std::vector<u8>& vram() { return vram_; }
    const std::vector<u8>& vram() const { return vram_; }
    const std::vector<u32>& framebuffer() const { return framebuffer_; }
    u8 paletteRaw(u8 index) const { return palette_raw_[index & 7]; }
    u32 paletteRgb(u8 index) const { return palette_[index & 7]; }
    void writePalette(u8 index, u8 data);
    void renderScanline(int v, bool flipped);
    void renderWholeFrame(bool flipped);
    static u16 bit3Address(u16 pixelAddress);

private:
    std::vector<u8> vram_;
    std::array<u8,8> palette_raw_;
    std::array<u32,8> palette_;
    std::vector<u32> framebuffer_;
};

} // namespace board_missilecommand
