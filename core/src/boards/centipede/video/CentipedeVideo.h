// Created by Jacob Hodgkins
#pragma once
#include "../core/Types.h"
#include <array>
#include <vector>
#include <cstddef>
namespace board_centipede {
class CentipedeVideo {
public:
    static constexpr int NativeWidth=240,NativeHeight=256;
    CentipedeVideo();
    void reset();
    bool loadGraphics(const u8* data,std::size_t size);
    void writePalette(u16 offset,u8 data);
    void render(const u8* video,const u8* sprite,bool trackballFlip);
    const std::vector<u32>& framebuffer()const{return fb_;}
private:
    static u32 rgb(u8 r,u8 g,u8 b){return 0xff000000u|(u32(r)<<16)|(u32(g)<<8)|u32(b);}
    u32 decodeColor(u8 data)const;
    void decodeGraphics();
    void putRaw(int x,int y,u32 c);
    std::array<u8,4096> gfx_{};
    // Predecoded 2-bpp pens. This both matches Atari's bitplane order and
    // removes bit extraction from the 60 Hz render hot path.
    std::array<u8,128*8*8> decodedChars_{};
    std::array<u8,128*16*8> decodedSprites_{};
    std::array<u32,4> chars_{};
    std::array<u32,4> sprites_{};
    std::vector<u32> fb_;
}; }
