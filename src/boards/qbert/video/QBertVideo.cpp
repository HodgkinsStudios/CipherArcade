// Created by Jacob Hodgkins

#include "QBertVideo.h"
#include <algorithm>

namespace board_qbert {
namespace {
// Gottlieb GG1/GG2 RGB ladder, matching MAME's compute_resistor_weights()
// call for this hardware: 2k, 1k, 470R, 240R with a 180R pulldown and
// automatic scaling to 0..255.  The table is exactly the rounded output of
// combine_weights() for all 4-bit input values.
static const u8 kGottliebComponent[16] = {
    0, 16, 33, 49, 70, 86, 102, 119,
    136, 153, 169, 185, 206, 222, 239, 255
};

inline int componentFromNibble(u8 n) { return kGottliebComponent[n & 0x0f]; }
}

QBertVideo::QBertVideo() : framebuffer_(NativeWidth*NativeHeight,0), output_(0) {
    bg_.fill(0); sprites_.fill(0); decoded_bg_.fill(0); decoded_sprites_.fill(0); pens_.fill(0); reset();
}
void QBertVideo::reset(){palram_.fill(0);for(unsigned i=0;i<16;++i)updatePalette(i);std::fill(framebuffer_.begin(),framebuffer_.end(),0);pens_.fill(0);output_=0;}
void QBertVideo::setBackgroundROM(const std::array<u8,0x2000>& rom){bg_=rom;decodeBackground();}
void QBertVideo::setSpriteROM(const std::array<u8,0x8000>& rom){sprites_=rom;decodeSprites();}
void QBertVideo::decodeBackground(){
    for(unsigned code=0;code<256;++code)for(int y=0;y<8;++y)for(int x=0;x<8;++x){
        const unsigned off=code*32u+static_cast<unsigned>(y)*4u+static_cast<unsigned>(x>>1);
        const u8 v=bg_[off&0x1fff];
        decoded_bg_[code*64u+static_cast<unsigned>(y*8+x)]=(x&1)?static_cast<u8>(v&15):static_cast<u8>(v>>4);
    }
}
void QBertVideo::decodeSprites(){
    for(unsigned code=0;code<256;++code)for(int y=0;y<16;++y)for(int x=0;x<16;++x){
        const unsigned bit=code*256u+static_cast<unsigned>(y)*16u+static_cast<unsigned>(x);u8 p=0;
        // MAME gfx_element::decode assigns the first plane listed by the
        // layout to the most-significant pen bit. Q*bert's ROM region order is
        // fg3,fg2,fg1,fg0, so those four quarters contribute bits 3,2,1,0.
        for(unsigned plane=0;plane<4;++plane){const unsigned byte=plane*0x2000u+(bit>>3);const unsigned shift=7u-(bit&7u);p|=static_cast<u8>(((sprites_[byte]>>shift)&1u)<<(3u-plane));}
        decoded_sprites_[code*256u+static_cast<unsigned>(y*16+x)]=p;
    }
}
void QBertVideo::paletteWrite(unsigned o,u8 d){o&=0x1f;palram_[o]=d;updatePalette(o>>1);}
void QBertVideo::updatePalette(unsigned i){u8 even=palram_[(i*2)&0x1f],odd=palram_[(i*2+1)&0x1f];int b=componentFromNibble(even&15),g=componentFromNibble((even>>4)&15),r=componentFromNibble(odd&15);palette_[i]=(static_cast<u32>(r)<<16)|(static_cast<u32>(g)<<8)|static_cast<u32>(b);}
void QBertVideo::setOutput(u8 d){output_=d;}

void QBertVideo::drawBackground(const std::array<u8,0x400>& vram,bool transparent){
    const bool fx=(output_&0x02)!=0,fy=(output_&0x04)!=0;

    // The tilemap is physically 256 lines tall but only 0..239 are visible.
    // Upright therefore displays source tile rows 0..29.  With TILEMAP_FLIPY,
    // rows 0..1 flip into the hidden 240..255 area and source rows 2..31 become
    // visible.  Selecting the visible source rows up front preserves exact
    // 256-line flip semantics without a per-pixel clipping branch.
    const int firstTileRow=fy?2:0;
    const int lastTileRow=fy?32:30;
    for(int ty=firstTileRow;ty<lastTileRow;++ty)for(int tx=0;tx<32;++tx){
        const u8 code=vram[static_cast<unsigned>(ty*32+tx)&0x3ff];
        const u8* tile=&decoded_bg_[static_cast<unsigned>(code)*64u];
        for(int py=0;py<8;++py)for(int px=0;px<8;++px){
            const u8 pen=tile[py*8+px];
            if(transparent&&pen==0)continue;
            int x=tx*8+px;
            int y=ty*8+py;
            if(fx)x=255-x;
            if(fy)y=255-y;
            pens_[static_cast<std::size_t>(y)*HardwareWidth+x]=pen;
        }
    }
}
void QBertVideo::drawSprites(const std::array<u8,0x100>& spr){
    const bool fx=(output_&0x02)!=0,fy=(output_&0x04)!=0;
    for(int o=0;o<256;o+=4){int sx=static_cast<int>(spr[o+1])-4;int sy=static_cast<int>(spr[o])-13;const unsigned code=255u^spr[o+2];if(fx)sx=233-sx;if(fy)sy=228-sy;const u8* pixels=&decoded_sprites_[code*256u];
        for(int py=0;py<16;++py)for(int px=0;px<16;++px){const int qx=fx?15-px:px,qy=fy?15-py:py;const u8 p=pixels[qy*16+qx];if(!p)continue;const int x=sx+px,y=sy+py;if(x<8||x>=256||y<0||y>=240)continue;pens_[static_cast<std::size_t>(y)*256+x]=p;}
    }
}
void QBertVideo::render(const std::array<u8,0x400>& vram,const std::array<u8,0x100>& spr){
    if(!(output_&1))drawBackground(vram,false);else pens_.fill(0);
    drawSprites(spr);if(output_&1)drawBackground(vram,true);
    for(int y=0;y<HardwareHeight;++y)for(int x=0;x<HardwareWidth;++x){const int ox=y,oy=HardwareWidth-1-x;framebuffer_[static_cast<std::size_t>(oy)*NativeWidth+ox]=color(pens_[static_cast<std::size_t>(y)*HardwareWidth+x]);}
}

} // namespace board_qbert
