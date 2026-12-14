#pragma once
#include "../core/Types.h"
#include <array>
#include <vector>
namespace board_kingballoon {
class KingBallVideo {
public:
    static const int RawWidth=256, RawHeight=224, NativeWidth=224, NativeHeight=256;
    KingBallVideo();
    void reset();
    void setGraphicsROM(const std::vector<u8>& v);
    void setColorPROM(const std::vector<u8>& v);
    void setFlipX(bool v){flip_x_=v;}
    void setFlipY(bool v){flip_y_=v;}
    bool flipX() const{return flip_x_;} bool flipY() const{return flip_y_;}
    // Full-frame helper used for initialization/tests. Runtime emulation uses the
    // scanline path below so video/object RAM changes take effect at beam time.
    void render(const std::array<u8,0x400>& vram,const std::array<u8,0x100>& objram);
    void beginFrame();
    void renderScanline(int screenY,const std::array<u8,0x400>& vram,const std::array<u8,0x100>& objram);
    void presentFrame();
    const std::vector<u32>& framebuffer() const{return framebuffer_;}
    const std::array<u32,32>& palette() const{return pal_;}
private:
    void decodeGraphics();
    u8 charPixel(unsigned code,int x,int y) const;
    u8 spritePixel(unsigned code,int x,int y) const;
    void rebuildPalette();
    void putRaw(int x,int screenY,u32 c);
    void drawSprites(const std::array<u8,0x100>& o);
    void drawBullets(const std::array<u8,0x100>& o);
    void drawSpritesScanline(int screenY,const std::array<u8,0x100>& o);
    void drawBulletsScanline(int screenY,const std::array<u8,0x100>& o);
    void rotate();
    bool flip_x_,flip_y_;
    std::vector<u8> gfx_,prom_;
    // Predecoded 2bpp graphics. This removes bit/plane arithmetic from the
    // per-frame hot path without changing the Galaxian graphics layout.
    std::array<u8,512u*8u*8u> chars_;
    std::array<u8,128u*16u*16u> sprites_;
    std::array<u32,32> pal_;
    std::vector<u32> raw_,framebuffer_;
};
}
