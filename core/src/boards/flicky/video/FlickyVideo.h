#pragma once
#include "../core/Types.h"
#include <array>
#include <vector>
namespace board_flicky {
class FlickyVideo {
public:
    static const int NativeWidth = 512;
    static const int NativeHeight = 224;
    FlickyVideo();
    void reset();
    void beginFrame();
    void setTileROM(const std::vector<u8>& v);
    void setSpriteROM(const std::vector<u8>& v);
    void setLookupPROM(const std::vector<u8>& v);
    void setVideoMode(u8 m){video_mode_=m;dirty_=true;}
    u8 videoMode()const{return video_mode_;}
    bool flipScreen()const{return (video_mode_&0x80)!=0;}
    void markDirty(){dirty_=true;}
    void markVideoRamDirty(unsigned offset);
    bool dirty() const { return dirty_; }
    int renderedScanlines() const { return next_scanline_; }
    const std::vector<u32>& framebuffer()const{return framebuffer_;}
    void render(const std::array<u8,0x1000>& vram,const std::array<u8,0x800>& spr,
                const std::array<u8,0x800>& pal,std::array<u8,64>& mixCollide,
                std::array<u8,1024>& spriteCollide,u8& mixSummary,u8& spriteSummary);
    void renderPartial(const std::array<u8,0x1000>& vram,const std::array<u8,0x800>& spr,
                       const std::array<u8,0x800>& pal,std::array<u8,64>& mixCollide,
                       std::array<u8,1024>& spriteCollide,u8& mixSummary,u8& spriteSummary,
                       int lastScanline);
private:
    void decodeTileROM();
    void rebuildDirtyTiles(const std::array<u8,0x1000>& vram);
    void drawSpritesRange(const std::array<u8,0x800>& spr,int minY,int maxY,
                          std::array<u8,1024>& collide,u8& summary);
    static u32 rgbFromPaletteByte(u8 v);
    std::vector<u8> tiles_,sprites_,lookup_;
    std::vector<u8> decoded_tiles_; // 2048 * 8 * 8 decoded 3bpp pens
    std::array<std::vector<u16>,2> tile_page_pixels_;
    std::array<u8,2048> tile_dirty_;
    std::vector<u16> sprite_bitmap_;
    std::vector<u32> framebuffer_;
    u8 video_mode_;
    bool dirty_;
    int next_scanline_;
};
}
