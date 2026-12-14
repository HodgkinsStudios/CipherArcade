// Created by Jacob Hodgkins
#include "CentipedeVideo.h"
#include <algorithm>
namespace board_centipede {
CentipedeVideo::CentipedeVideo():fb_(NativeWidth*NativeHeight,0xff000000){reset();}
void CentipedeVideo::reset(){
    std::fill(fb_.begin(),fb_.end(),0xff000000);
    chars_.fill(0xff000000);
    sprites_.fill(0xff000000);
}
bool CentipedeVideo::loadGraphics(const u8*d,std::size_t n){
    if(!d||n!=gfx_.size())return false;
    std::copy(d,d+n,gfx_.begin());
    decodeGraphics();
    return true;
}
void CentipedeVideo::decodeGraphics(){
    // Atari/MAME layout lists the second 2 KiB half first. MAME assigns the
    // first listed plane the most-significant pen bit, so ROM 211 (first half)
    // is the low pen bit and ROM 212 (second half) is the high pen bit. The
    // same data is interpreted as 8x8 characters and 8x16 motion objects.
    for(int code=0;code<128;++code){
        for(int y=0;y<8;++y){
            const int row=code*8+y;
            const u8 lo=gfx_[row], hi=gfx_[2048+row];
            for(int x=0;x<8;++x){
                const int bit=7-x;
                decodedChars_[(code*8+y)*8+x]=u8(((lo>>bit)&1)|(((hi>>bit)&1)<<1));
            }
        }
        for(int y=0;y<16;++y){
            const int row=code*16+y;
            const u8 lo=gfx_[row], hi=gfx_[2048+row];
            for(int x=0;x<8;++x){
                const int bit=7-x;
                decodedSprites_[(code*16+y)*8+x]=u8(((lo>>bit)&1)|(((hi>>bit)&1)<<1));
            }
        }
    }
}
u32 CentipedeVideo::decodeColor(u8 data)const{
    const u8 inv=u8(~data);
    u8 r=(inv&1)?255:0,g=(inv&2)?255:0,b=(inv&4)?255:0;
    if(inv&8){if(b)b=0xc0;else if(g)g=0xc0;}
    return rgb(r,g,b);
}
void CentipedeVideo::writePalette(u16 o,u8 d){
    o&=15;
    // Only offsets with address bit 2 set are physically selected as palette
    // RAM. 4..7 drive the four character pens; 12..15 drive sprite colors.
    if(o>=4&&o<8)chars_[o-4]=decodeColor(d);
    else if(o>=12)sprites_[o-12]=decodeColor(d);
}
void CentipedeVideo::putRaw(int x,int y,u32 c){
    if(x<0||x>=256||y<0||y>=240)return;
    // Driver orientation is ROT270: raw board coordinate (x,y) becomes the
    // native portrait framebuffer coordinate (y,255-x).
    const int ox=y,oy=255-x;
    if(ox>=0&&ox<NativeWidth&&oy>=0&&oy<NativeHeight)
        fb_[(std::size_t)oy*NativeWidth+ox]=c;
}
void CentipedeVideo::render(const u8* v,const u8* s,bool trackballFlip){
    std::fill(fb_.begin(),fb_.end(),0xff000000);

    // Hardware tilemap is 32x32; only rows 0..29 are visible. Tile bits 6/7
    // independently flip the character. Output latch Q7 does NOT globally
    // flip Centipede's tilemap.
    for(int ty=0;ty<30;++ty)for(int tx=0;tx<32;++tx){
        const u8 d=v[ty*32+tx];
        const int code=(d&0x3f)+0x40;
        const bool fx=(d&0x40)!=0,fy=(d&0x80)!=0;
        for(int py=0;py<8;++py){
            const int sy=fy?7-py:py;
            const std::size_t base=(std::size_t(code)*8+std::size_t(sy))*8;
            for(int px=0;px<8;++px){
                const int sx=fx?7-px:px;
                const u8 pen=decodedChars_[base+std::size_t(sx)];
                putRaw(tx*8+px,ty*8+py,chars_[pen]);
            }
        }
    }

    // Sixteen 8x16 motion objects. Q7 only moves the 8-pixel sprite clipping
    // strip from the right edge to the left edge; it does not mirror sprites.
    const int clipMinX=trackballFlip?8:0;
    const int clipMaxX=trackballFlip?255:247;
    for(int o=0;o<16;++o){
        const u8 pic=s[o],col=s[o+0x30];
        const int code=((pic&0x3e)>>1)|((pic&1)<<6);
        const bool fx=(pic&0x40)!=0,fy=(pic&0x80)!=0;
        const int x=s[o+0x20],y=240-s[o+0x10];
        for(int py=0;py<16;++py){
            const int sy=fy?15-py:py;
            const std::size_t base=(std::size_t(code)*16+std::size_t(sy))*8;
            for(int px=0;px<8;++px){
                const int rx=x+px;
                if(rx<clipMinX||rx>clipMaxX)continue;
                const int sx=fx?7-px:px;
                const u8 pen=decodedSprites_[base+std::size_t(sx)];
                if(!pen)continue;
                const int sel=(pen==1)?(col&3):(pen==2)?((col>>2)&3):((col>>4)&3);
                if(sel==0)continue;
                putRaw(rx,y+py,sprites_[sel]);
            }
        }
    }
}
}
