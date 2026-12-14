// Created by Jacob Hodgkins
#include "MillipedeVideo.h"
#include <algorithm>

namespace board_millipede {
MillipedeVideo::MillipedeVideo():tile_pixels_(256u*64u,0),sprite_pixels_(128u*128u,0),raster_(RasterWidth*RasterHeight,0),framebuffer_(NativeWidth*NativeHeight,0){reset();}
void MillipedeVideo::reset(){
    palette_ram_.fill(0xff);
    for(std::size_t i=0;i<palette_rgb_.size();++i)palette_rgb_[i]=rgbFromPaletteByte(palette_ram_[i]);
    std::fill(raster_.begin(),raster_.end(),0);
    std::fill(framebuffer_.begin(),framebuffer_.end(),0);
}
void MillipedeVideo::setGfx(const std::vector<u8>& bytes){gfx_=bytes;decodeGfx();}
void MillipedeVideo::writePalette(u8 offset,u8 data){const u8 i=offset&0x1f;palette_ram_[i]=data;palette_rgb_[i]=rgbFromPaletteByte(data);}

void MillipedeVideo::decodeGfx(){
    std::fill(tile_pixels_.begin(),tile_pixels_.end(),0);
    std::fill(sprite_pixels_.begin(),sprite_pixels_.end(),0);
    if(gfx_.size()<0x1000)return;
    // MAME's gfx decoder assigns the first listed plane the most-significant
    // pen bit.  gfx_8x8x2_planar lists { RGN_FRAC(1,2), 0 }, therefore the
    // second 0x800 bytes are pen bit 1 and the first 0x800 are pen bit 0.
    for(int code=0;code<256;++code)for(int y=0;y<8;++y){
        const std::size_t off=static_cast<std::size_t>(code)*8u+static_cast<std::size_t>(y);
        const u8 p0=gfx_[off],p1=gfx_[0x800+off];
        for(int x=0;x<8;++x)tile_pixels_[(static_cast<std::size_t>(code)*8u+y)*8u+x]=static_cast<u8>(((p0>>(7-x))&1u)|(((p1>>(7-x))&1u)<<1));
    }
    // Sprite layout shares the same planes but consumes 16 bytes per element.
    for(int code=0;code<128;++code)for(int y=0;y<16;++y){
        const std::size_t off=static_cast<std::size_t>(code)*16u+static_cast<std::size_t>(y);
        const u8 p0=gfx_[off],p1=gfx_[0x800+off];
        for(int x=0;x<8;++x)sprite_pixels_[(static_cast<std::size_t>(code)*16u+y)*8u+x]=static_cast<u8>(((p0>>(7-x))&1u)|(((p1>>(7-x))&1u)<<1));
    }
}

u8 MillipedeVideo::gfxPixel8(int code,int x,int y)const{
    code&=0xff;x&=7;y&=7;
    return tile_pixels_[(static_cast<std::size_t>(code)*8u+static_cast<std::size_t>(y))*8u+static_cast<std::size_t>(x)];
}
u8 MillipedeVideo::gfxPixel16(int code,int x,int y)const{
    code&=0x7f;x&=7;y&=15;
    return sprite_pixels_[(static_cast<std::size_t>(code)*16u+static_cast<std::size_t>(y))*8u+static_cast<std::size_t>(x)];
}

u32 MillipedeVideo::rgbFromPaletteByte(u8 data){
    // Exact resistor-weight arithmetic used for Millipede's 3R/2G/3B RAM DAC.
    const u8 n=static_cast<u8>(~data);
    const int r=0x21*((n>>5)&1)+0x47*((n>>6)&1)+0x97*((n>>7)&1);
    const int g=0x47*((n>>3)&1)+0x97*((n>>4)&1);
    const int b=0x21*((n>>0)&1)+0x47*((n>>1)&1)+0x97*((n>>2)&1);
    return (static_cast<u32>(r)<<16)|(static_cast<u32>(g)<<8)|static_cast<u32>(b);
}

u32 MillipedeVideo::tileColor(int color,int pen)const{return palette_rgb_[((color&3)*4+(pen&3))&0x0f];}

bool MillipedeVideo::spriteColor(u8 colorCode,int pen,u32& out)const{
    if((pen&3)==0)return false;
    int selector=0;
    if(pen==1)selector=colorCode&0x03;
    else if(pen==2)selector=(colorCode>>2)&0x03;
    else selector=(colorCode>>4)&0x03;
    if(selector==0)return false; // Atari's pen mask makes selector zero transparent.
    const int bank=(colorCode>>6)&3;
    out=palette_rgb_[0x10+bank*4+selector];
    return true;
}

void MillipedeVideo::rotate270(){
    // ROT270 = 90 degrees counter-clockwise: destination 240x256.
    for(int sy=0;sy<RasterHeight;++sy){
        const u32* src=&raster_[static_cast<std::size_t>(sy)*RasterWidth];
        for(int sx=0;sx<RasterWidth;++sx)framebuffer_[static_cast<std::size_t>(RasterWidth-1-sx)*NativeWidth+sy]=src[sx];
    }
}

void MillipedeVideo::render(const u8* videoRam,const u8* spriteRam,bool flipScreen){
    if(!videoRam||!spriteRam){std::fill(raster_.begin(),raster_.end(),0);rotate270();return;}

    // The 32x30 tilemap covers the complete 256x240 visible raster, so there is
    // no reason to clear 61,440 pixels before immediately overwriting all of
    // them. Use direct decoded-glyph and palette pointers in this hot loop.
    // VIDROT flips pixels inside each tile but does not reverse tile positions.
    for(int ty=0;ty<30;++ty){
        for(int tx=0;tx<32;++tx){
            const u8 data=videoRam[ty*32+tx];
            const int bank=(data>>6)&1;
            const int color=(data>>6)&3;
            const int code=(data&0x3f)+0x40+bank*0x80;
            const u8* glyph=&tile_pixels_[static_cast<std::size_t>(code&0xff)*64u];
            const u32* pal=&palette_rgb_[static_cast<std::size_t>(color&3)*4u];
            const int baseX=tx*8,baseY=ty*8;
            for(int py=0;py<8;++py){
                u32* dst=&raster_[static_cast<std::size_t>(baseY+py)*RasterWidth+baseX];
                const int gy=flipScreen?7-py:py;
                const u8* src=glyph+static_cast<std::size_t>(gy)*8u;
                if(!flipScreen){
                    for(int px=0;px<8;++px)dst[px]=pal[src[px]&3u];
                }else{
                    for(int px=0;px<8;++px)dst[px]=pal[src[7-px]&3u];
                }
            }
        }
    }

    // 16 hardware sprites. Normal orientation clips the rightmost 8 pixels.
    for(int i=0;i<16;++i){
        const u8 attr=spriteRam[i];
        const int code=((attr&0x3e)>>1)|((attr&0x01)<<6);
        const u8 color=spriteRam[i+0x30];
        const bool flipx=flipScreen;
        bool flipy=(attr&0x80)!=0;
        const int x=spriteRam[i+0x20];
        const int y=240-spriteRam[i+0x10];
        if(flipx)flipy=!flipy;
        for(int py=0;py<16;++py){
            const int dy=y+py;if(dy<0||dy>=RasterHeight)continue;
            const int gy=flipy?15-py:py;
            u32* row=&raster_[static_cast<std::size_t>(dy)*RasterWidth];
            for(int px=0;px<8;++px){
                const int dx=x+px;if(dx<0||dx>=RasterWidth)continue;
                if(!flipScreen&&dx>247)continue;
                if(flipScreen&&dx<8)continue;
                const int gx=flipx?7-px:px;
                u32 c=0;if(spriteColor(color,gfxPixel16(code,gx,gy),c))row[dx]=c;
            }
        }
    }
    rotate270();
}

} // namespace board_millipede
