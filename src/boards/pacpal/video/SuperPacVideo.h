// Created by Jacob Hodgkins
#pragma once
#include "../core/Types.h"
#include <array>
#include <vector>
namespace board_pacpal {
class SuperPacVideo {
public:
 static const int NativeWidth=224,NativeHeight=288;
 static const int PhysicalWidth=288,PhysicalHeight=224;
 SuperPacVideo();void reset();
 void configure(const std::vector<u8>&tiles,const std::vector<u8>&sprites,const std::vector<u8>&pal,const std::vector<u8>&clut,const std::vector<u8>&slut);
 void render(const std::array<u8,0x800>&vram,const std::array<u8,0x1800>&ram,bool flip);
 const std::vector<u32>&framebuffer()const{return fb_;}
private:
 std::vector<u32>fb_;
 std::array<u32,PhysicalWidth*PhysicalHeight>physical_,background_;
 std::array<u8,PhysicalWidth*PhysicalHeight>spritePlane_;
 std::array<u8,0x800>backgroundVram_;
 struct PriorityPixel{unsigned index;u32 color;};
 std::vector<unsigned>spriteTouched_;
 std::vector<PriorityPixel>priorityPixels_;
 std::vector<u8>tilePix_,spritePix_,tileMapped_,spriteMapped_;
 std::array<u32,32>rgb_;std::array<u8,256>clut_,slut_;std::array<u16,36*28>scanMap_;bool ready_,backgroundValid_,backgroundFlip_;
 int scan(int col,int row)const;
 void drawTiles(const std::array<u8,0x800>&vram,bool priorityPass,bool flip);
 void rebuildPriorityOverlay(const std::array<u8,0x800>&vram,bool flip);
 void applyPriorityOverlay();
 void drawSpritePlane(const std::array<u8,0x1800>&ram,int off,bool flip);
 void composeSprites(bool superPriorityOnly);
 void rotateToNative();
};
}
