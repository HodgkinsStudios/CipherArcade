#pragma once
#include "../core/Types.h"
#include <array>
#include <vector>
namespace board_mariobros {
class MarioVideo {
public:
    static const int NativeWidth=256;
    static const int NativeHeight=224;
    MarioVideo();
    void reset();
    bool installROMs(const std::vector<u8>& chars,const std::vector<u8>& sprites,const std::vector<u8>& paletteProm);
    void setGfxBank(bool v) { gfx_bank_=v; }
    void setPaletteBank(bool v) { palette_bank_=v; }
    void setFlipScreen(bool v) { flip_screen_=v; }
    void setScroll(u8 v) { scroll_y_=static_cast<u8>(v+17); }
    void setStandardMonitor(bool v) { if (standard_monitor_ != v) { standard_monitor_=v; rebuildPalette(); } }
    bool standardMonitor() const { return standard_monitor_; }
    bool gfxBank() const { return gfx_bank_; }
    bool paletteBank() const { return palette_bank_; }
    bool flipScreen() const { return flip_screen_; }
    u8 scrollY() const { return scroll_y_; }
    void render(const std::array<u8,0x400>& videoram,const std::array<u8,0x400>& spriteram);
    // Render one physical raster line.  This lets the board scheduler preserve
    // video-register changes made between scanlines instead of taking one
    // end-of-frame snapshot.
    void renderScanline(int rawY,const std::array<u8,0x400>& videoram,const std::array<u8,0x400>& spriteram);
    const std::vector<u32>& framebuffer() const { return framebuffer_; }
private:
    void rebuildGraphics();
    void rebuildPalette();
    void rebuildColoredChars();
    u8 charPixel(int code,int x,int y) const;
    u8 spritePixel(int code,int x,int y) const;
    void putRaw(int x,int rawY,u8 pen,bool transparent);
    bool gfx_bank_,palette_bank_,flip_screen_,standard_monitor_;
    u8 scroll_y_;
    std::vector<u8> chars_rom_,sprites_rom_,palette_prom_;
    std::array<u8,512*64> chars_decoded_;
    std::array<u8,256*256> sprites_decoded_;
    std::array<u32,256> palette_;
    std::array<u32,2*512*64> colored_chars_;
    std::vector<u32> framebuffer_;
};
}
