// Created by Jacob Hodgkins

#pragma once
#include "../core/Types.h"
#include "../rom/RomSet.h"
#include <array>
#include <vector>
namespace board_digdugii {
class DigDug2Video {
public:
    static const int NativeWidth=224;
    static const int NativeHeight=288;
    DigDug2Video();
    void reset();
    void setROM(const DigDug2RomSet& rom);
    void render(const std::array<u8,0x1000>& videoRam,const std::array<u8,0x1800>& workRam,u8 scroll,bool flip);
    const std::vector<u32>& framebuffer()const{return framebuffer_;}
    const std::array<u32,32>& paletteRGB()const{return indirectRGB_;}
    u64 tileDecodeFingerprint() const;
    u64 spriteDecodeFingerprint() const;
private:
    std::array<u8,256*64> decodedTiles_;
    std::array<u8,256*256> decodedSprites_;
    std::array<u32,32> indirectRGB_;
    std::array<u8,256> tileIndirect_;
    std::array<u8,256> spriteIndirect_;
    std::array<u8,64> tileOpaqueMask_;
    std::array<u16,16> spriteOpaqueMask_;
    std::array<u16,36*60> tileMap_;
    std::vector<u32> framebuffer_;
    std::array<u8,288*224> hwPens_;
    bool romReady_;
    int tileMapIndex(int col,int row)const;
    u8 tilePixel(u8 code,int x,int y)const{return decodedTiles_[static_cast<std::size_t>(code)*64+y*8+x];}
    u8 spritePixel(u8 code,int x,int y)const{return decodedSprites_[static_cast<std::size_t>(code)*256+y*16+x];}
    void drawTileLayer(const std::array<u8,0x1000>&v,u8 scroll,bool highOnly,bool transparent31,bool flip);
    void drawSprites(const std::array<u8,0x1800>&w,bool flip);
};
}
