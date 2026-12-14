#pragma once
#include "../core/Types.h"
#include <array>
#include <vector>
namespace board_bubblebobble {
class BubbleVideo {
public:
    static const int NativeWidth=256;
    static const int NativeHeight=224;
    static const int RawWidth=256;
    static const int RawHeight=256;
    static const unsigned TileCount=16384;
    BubbleVideo();
    void reset();
    void setGraphicsROM(const std::vector<u8>& gfx);
    void setVideoPROM(const std::vector<u8>& prom);
    void setFlipScreen(bool f){ flip_screen_=f; dirty_=true; }
    bool flipScreen() const { return flip_screen_; }
    void setEnabled(bool e){ enabled_=e; dirty_=true; }
    bool enabled() const { return enabled_; }
    void markDirty(){ dirty_=true; }
    bool dirty() const { return dirty_; }
    void render(const std::array<u8,0x1d00>& videoRam,
                const std::array<u8,0x300>& objectRam,
                const std::array<u8,0x200>& paletteRam);
    const std::vector<u32>& framebuffer() const { return framebuffer_; }
    // Exposed for deterministic color self-tests. Matches MAME RGBx_444,
    // ENDIANNESS_BIG: R=bits15..12, G=11..8, B=7..4.
    static u32 decodePaletteWord(u8 high,u8 low);
private:
    void decodeGraphics();
    u8 gfxPixel(unsigned code,int x,int y) const;
    void drawTile(int x,int y,unsigned code,unsigned color,bool fx,bool fy,const std::array<u32,256>& palette);
    std::vector<u8> gfx_, decoded_gfx_, prom_;
    std::vector<u32> raw_, framebuffer_;
    bool flip_screen_, enabled_, dirty_;
};
}
