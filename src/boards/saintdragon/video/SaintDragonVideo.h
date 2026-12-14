#pragma once
#include "../core/Types.h"
#include <array>
#include <vector>
namespace board_saintdragon {
class SaintDragonVideo {
public:
    static constexpr int NativeWidth=256, NativeHeight=224;
    SaintDragonVideo();
    void reset();
    void setGraphics(const std::vector<u8>& s1,const std::vector<u8>& s2,const std::vector<u8>& s3,
                     const std::vector<u8>& sprites,const std::vector<u8>& prom);
    const std::vector<u32>& framebuffer() const { return framebuffer_; }
    u16 paletteRead(std::size_t i) const { return i<palette_.size()?palette_[i]:0xffff; }
    void paletteWrite(std::size_t i,u16 v,u16 mask=0xffff);
    static u32 decodePaletteWord(u16 raw);
    u16 objectRead(std::size_t i) const { return i<object_.size()?object_[i]:0xffff; }
    void objectWrite(std::size_t i,u16 v,u16 mask=0xffff);
    u16 scrollRead(int layer,std::size_t i)const;
    void scrollWrite(int layer,std::size_t i,u16 v,u16 mask=0xffff);
    u16 scrollRegRead(int layer,int reg)const;
    void scrollRegWrite(int layer,int reg,u16 v,u16 mask=0xffff);
    u16 activeLayers() const { return active_layers_; }
    void setActiveLayers(u16 v,u16 mask=0xffff);
    u16 spriteFlag() const { return sprite_flag_; }
    void setSpriteFlag(u16 v,u16 mask=0xffff);
    u16 screenFlag() const { return screen_flag_; }
    void setScreenFlag(u16 v,u16 mask=0xffff);
    void renderScanline(int boardScanline);
    void vblankBuffer(const u8* workRam,std::size_t workSize);
private:
    static u16 combine(u16 oldv,u16 v,u16 mask){return static_cast<u16>((oldv&~mask)|(v&mask));}
    static int sign9(int v){v&=0x1ff;return (v&0x100)?v-0x200:v;}
    static void decodePacked8x8(const std::vector<u8>& packed,std::vector<u8>& decoded);
    void rebuildPaletteEntry(std::size_t i);
    void rebuildPriorityTables();
    void rebuildSpriteCache();
    void renderLayerLine(int layer,int boardScanline,std::array<u16,NativeWidth>& packed) const;
    void buildSpriteLine(int yBoard,std::array<u16,NativeWidth>& pix);
    u32 paletteColor(u16 pen) const { return palette_rgb_[pen&0x3ff]; }

    struct PreparedSprite {
        int sx=0,sy=0;
        u16 code=0,attr=0;
        bool flipx=false,flipy=false;
    };

    std::vector<u32> framebuffer_;
    std::array<u16,0x400> palette_{};
    std::array<u32,0x400> palette_rgb_{};
    std::array<u16,0x1000> object_{};
    std::array<std::array<u16,0x2000>,3> scroll_{};
    std::array<std::array<u16,3>,3> scroll_regs_{};
    u16 active_layers_=0,sprite_flag_=0,screen_flag_=0;
    std::array<u16,0x1000> object_buf1_{},object_buf2_{};
    std::array<u16,0x1000> sprite_buf1_{},sprite_buf2_{};
    // Persistent sprite-effect bitmap. Low 10 bits are the palette pen,
    // bit 14 is the split-sprite priority, bit 15 is a transient current-pass
    // drawn marker; 0x7fff is transparent. This mirrors the reference driver's
    // packed sprite bitmap and avoids a parallel priority plane.
    std::array<std::array<u16,NativeWidth>,NativeHeight> sprite_trail_pen_{};

    // Sprite/object RAM is stable for an entire displayed frame because the
    // hardware is two frames buffered. Build exact-order per-scanline lists
    // once at vblank instead of rescanning every object for every scanline.
    std::array<std::vector<PreparedSprite>,2> prepared_sprites_{};
    std::array<std::array<std::vector<u16>,NativeHeight>,2> sprite_line_indices_{};

    // PROM-derived selector: [priority code][raw layer-enable bits][5 input
    // state bits] -> chosen source layer 0..3, or 0xff for backdrop. This is
    // a pure cache of the exact priority PROM truth table.
    std::array<std::array<std::array<u8,32>,8>,16> priority_selector_{};
    std::array<u8,16> priority_bottom_{};
    bool priority_prom_valid_=false;

    // Graphics are decoded once at ROM load. The board format is packed 4bpp,
    // but keeping one byte per pixel removes nibble extraction from the hot
    // scanline path without changing emulated data or timing.
    std::vector<u8> decoded_gfx_[3];
    std::vector<u8> decoded_sprite_;
    std::vector<u8> prom_;
};
}
