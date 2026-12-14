#pragma once
#include "../core/Types.h"
#include "../rom/EmbeddedDonkeyKongROM.h"
#include <array>
#include <vector>
namespace board_donkeykong {
class DonkeyKongVideo {
public:
    static const int NativeWidth = 224;
    static const int NativeHeight = 256;
    DonkeyKongVideo();
    void reset();
    void installRom(const EmbeddedDonkeyKongRomSet* rom);
    void render(const std::array<u8,0x400>& videoRam,
                const std::array<u8,0x400>& spriteRam,
                int paletteBank, int spriteBank, bool flipScreen);
    void renderScanline(int rawScanline,
                        const std::array<u8,0x400>& videoRam,
                        const std::array<u8,0x400>& spriteRam,
                        int paletteBank, int spriteBank, bool flipScreen);
    const std::vector<u32>& framebuffer() const { return framebuffer_; }
    // Deterministic video-conformance accessors used by the regression suite.
    u8 decodedCharPixel(int code,int x,int y) const { return charPixel(code,x,y); }
    u8 decodedSpritePixel(int code,int x,int y) const { return spritePixel(code,x,y); }
    u32 paletteColor(int index) const { return (index>=0 && index<256)?palette_[static_cast<std::size_t>(index)]:0xff000000u; }
    u8 tileColorCode(int index) const { return (index>=0 && index<0x400)?tile_color_code_[static_cast<std::size_t>(index)]:0; }
private:
    u8 charPixel(int code, int x, int y) const;
    u8 spritePixel(int code, int x, int y) const;
    void buildPalette();
    void buildGraphicsCache();
    const EmbeddedDonkeyKongRomSet* rom_;
    std::array<u32,256> palette_;
    std::array<u8,256*64> decoded_chars_;
    std::array<u8,128*256> decoded_sprites_;
    std::array<u8,0x400> tile_color_code_;
    std::vector<u32> framebuffer_;
};
} // namespace board_donkeykong
