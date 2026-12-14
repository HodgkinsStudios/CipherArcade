#pragma once
#include "../core/Types.h"
#include <array>
#include <vector>
namespace board_rainbowislands {
class Bus;
class RainbowVideo {
public:
 static const int NativeWidth=320, NativeHeight=224;
 RainbowVideo();
 void reset();
 void setGraphicsROM(const std::vector<u8>& tiles,const std::vector<u8>& sprites);
 void render(const Bus& bus);
 const std::vector<u32>& framebuffer()const{return framebuffer_;}
private:
 std::vector<u8> tiles_,sprites_,decTiles_,decSprites_;
 std::vector<u32> framebuffer_;
 std::array<u32,2048> paletteCache_;
 void decode();
 void rebuildPalette(const Bus& bus);
 inline u8 tilePixel(int code,int x,int y)const{return (code>=0 && (std::size_t)code*64<decTiles_.size())?decTiles_[(std::size_t)code*64+y*8+x]:0;}
 inline u8 spritePixel(int code,int x,int y)const{return (code>=0 && (std::size_t)code*256<decSprites_.size())?decSprites_[(std::size_t)code*256+y*16+x]:0;}
 inline u32 color(int pen)const{return paletteCache_[pen&0x7ff];}
 void drawLayer(const Bus& bus,int layer,bool opaque);
 void drawSprites(const Bus& bus);
};
}
