// Created by Jacob Hodgkins
#pragma once
#include "../core/Types.h"
#include <array>
#include <vector>
namespace board_mappy {

struct MappyVideoStateSnapshot {
    std::vector<u32> framebuffer;
};

class MappyVideo {
public:
 static const int NativeWidth=224,NativeHeight=288;
 static const int PhysicalWidth=288,PhysicalHeight=224;
 MappyVideo(); void reset();
 void configure(const std::vector<u8>&tiles,const std::vector<u8>&sprites,const std::vector<u8>&pal,const std::vector<u8>&clut,const std::vector<u8>&slut);
 void render(const std::array<u8,0x1000>&vram,const std::array<u8,0x1800>&ram,int scroll,bool flip);
 const std::vector<u32>& framebuffer()const{return fb_;}
 const std::array<u32,32>& indirectPalette() const { return rgb_; }
 MappyVideoStateSnapshot captureState() const { MappyVideoStateSnapshot s; s.framebuffer = fb_; return s; }
 bool restoreState(const MappyVideoStateSnapshot& s) { return restoreDisplayFramebuffer(s.framebuffer); }
 bool restoreDisplayFramebuffer(const std::vector<u32>& frame) {
  if(frame.size()!=fb_.size()) return false;
  fb_=frame;
  return true;
 }
private:
 std::vector<u32>fb_;
 std::array<u32,PhysicalWidth*PhysicalHeight>physical_;
 std::vector<u8>tilePix_,spritePix_,tileMapped_,spriteMapped_;
 std::array<u32,32>rgb_;
 std::array<u8,256>clut_,slut_;
 std::array<u16,36*60>scanMap_;
 bool ready_;
 u8 tilePixel(unsigned code,int x,int y)const;
 u8 spritePixel(unsigned code,int x,int y)const;
 int scan(int col,int row)const;
 void drawTiles(const std::array<u8,0x1000>&vram,int scroll,bool priorityPass,bool flip);
 void drawSprite(const std::array<u8,0x1800>&ram,int off,bool flip);
 void rotateToNative();
};
}
