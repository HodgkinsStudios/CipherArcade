#pragma once
#include "../core/Types.h"
#include <array>
#include <vector>
namespace board_kungfumaster {
class M62Video {
public:
    static const int NativeWidth=256;
    static const int NativeHeight=256;
    M62Video();
    void reset();
    void setFlipScreen(bool v){ flip_screen_=v; }
    bool flipScreen() const { return flip_screen_; }
    void setTileROM(const std::vector<u8>& v);
    void setSpriteROM(const std::vector<u8>& v);
    void setSpriteHeightPROM(const std::vector<u8>& v);
    void setTileColorPROM(const std::vector<u8>& v);
    void setSpriteColorPROM(const std::vector<u8>& v);
    void markDirty(){ dirty_=true; }
    void renderFrame(const std::array<u8,0x1000>& tileRam,
                     const std::array<u8,0x100>& spriteRam,
                     u16 hscroll);
    const std::vector<u32>& framebuffer() const { return framebuffer_; }
private:
    void rebuildGraphics();
    void rebuildPalettes();
    void drawTileLayer(const std::array<u8,0x1000>& tileRam,u16 hscroll,int category);
    void drawSprites(const std::array<u8,0x100>& spriteRam);
    void drawOneSprite(int code,int color,int sx,int sy,bool flipx,bool flipy);
    static u32 makeColor(u8 r,u8 g,u8 b);
    bool flip_screen_,dirty_;
    std::vector<u8> tile_rom_,sprite_rom_,height_prom_,tile_prom_,sprite_prom_;
    std::vector<u8> tiles_,sprites_;
    std::array<u32,256> tile_palette_,sprite_palette_;
    std::vector<u32> framebuffer_;
};
}
