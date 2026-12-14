#include "BubbleVideo.h"
#include <algorithm>
namespace board_bubblebobble {
BubbleVideo::BubbleVideo():decoded_gfx_(TileCount*64u,15),raw_(RawWidth*RawHeight,0),framebuffer_(NativeWidth*NativeHeight,0),flip_screen_(false),enabled_(false),dirty_(true){}
void BubbleVideo::reset(){ std::fill(raw_.begin(),raw_.end(),0); std::fill(framebuffer_.begin(),framebuffer_.end(),0); flip_screen_=false; enabled_=false; dirty_=true; }
void BubbleVideo::setGraphicsROM(const std::vector<u8>& g){gfx_=g;decodeGraphics();dirty_=true;}
void BubbleVideo::setVideoPROM(const std::vector<u8>& p){prom_=p;dirty_=true;}
void BubbleVideo::decodeGraphics(){
    std::fill(decoded_gfx_.begin(),decoded_gfx_.end(),15);
    if(gfx_.size()<0x80000)return;
    const unsigned halfBits=0x40000u*8u;
    static const unsigned xo[8]={3,2,1,0,11,10,9,8};
    for(unsigned code=0;code<TileCount;++code){
        u8* dst=&decoded_gfx_[code*64u];
        for(unsigned y=0;y<8;++y)for(unsigned x=0;x<8;++x){
            unsigned pix=0;
            const unsigned base=code*128u+y*16u+xo[x];
            const unsigned offs[4]={base,base+4u,base+halfBits,base+halfBits+4u};
            for(unsigned p=0;p<4;++p){const unsigned bit=offs[p],byte=bit>>3,b=7u-(bit&7u);pix|=((gfx_[byte]>>b)&1u)<<(3u-p);}
            dst[y*8u+x]=static_cast<u8>(pix);
        }
    }
}
u8 BubbleVideo::gfxPixel(unsigned code,int x,int y) const {
    if(code>=TileCount||x<0||x>7||y<0||y>7||decoded_gfx_.size()<TileCount*64u)return 15;
    return decoded_gfx_[code*64u+unsigned(y)*8u+unsigned(x)];
}
u32 BubbleVideo::decodePaletteWord(u8 high,u8 low){
    const unsigned w=(unsigned(high)<<8)|low;
    const unsigned rr=((w>>12)&15u)*17u,gg=((w>>8)&15u)*17u,bb=((w>>4)&15u)*17u;
    return (rr<<16)|(gg<<8)|bb;
}
void BubbleVideo::drawTile(int x,int y,unsigned code,unsigned color,bool fx,bool fy,const std::array<u32,256>& pal){
    if(code>=TileCount)return;
    const u8* src=&decoded_gfx_[code*64u];
    for(int py=0;py<8;++py){
        const int sy=fy?7-py:py;
        for(int px=0;px<8;++px){
            const int sx=fx?7-px:px;const u8 pen=src[sy*8+sx];if(pen==15)continue;
            const int dx=x+px,dy=y+py;if(static_cast<unsigned>(dx)>=256u||static_cast<unsigned>(dy)>=256u)continue;
            raw_[dy*256+dx]=pal[(color*16u+pen)&255u];
        }
    }
}
void BubbleVideo::render(const std::array<u8,0x1d00>& vr,const std::array<u8,0x300>& obj,const std::array<u8,0x200>& palram){
    std::array<u32,256> pal;
    for(unsigned i=0;i<256;++i)pal[i]=decodePaletteWord(palram[i*2],palram[i*2+1]);
    std::fill(raw_.begin(),raw_.end(),pal[255]);
    if(enabled_&&prom_.size()>=0x100){
        int sx=0;
        for(unsigned offs=0;offs<obj.size();offs+=4){
            if((obj[offs]|obj[offs+1]|obj[offs+2]|obj[offs+3])==0)continue;
            const unsigned gfx_num=obj[offs+1],attr=obj[offs+3];
            const u8* pl=&prom_[0x80+((gfx_num&0xe0)>>1)];
            unsigned go=(gfx_num&0x1f)*0x80u;if((gfx_num&0xa0)==0xa0)go|=0x1000u;
            const int sy=-int(obj[offs]);
            for(int yc=0;yc<32;++yc){
                const u8 pv=pl[yc/2];if(pv&8)continue;
                if(!(pv&4)){sx=int(obj[offs+2]);if(attr&0x40)sx-=256;}
                for(int xc=0;xc<2;++xc){
                    const unsigned vo=go+unsigned(xc)*0x40u+unsigned(yc&7)*2u+unsigned(pv&3)*0x10u;
                    if(vo+1>=vr.size())continue;
                    const unsigned code=vr[vo]+256u*(vr[vo+1]&3u)+1024u*(attr&0x0fu);
                    const unsigned color=(vr[vo+1]&0x3cu)>>2;bool fx=(vr[vo+1]&0x40)!=0,fy=(vr[vo+1]&0x80)!=0;
                    int x=sx+xc*8,y=(sy+yc*8)&0xff;
                    if(flip_screen_){x=248-x;y=248-y;fx=!fx;fy=!fy;}
                    drawTile(x,y,code,color,fx,fy,pal);
                }
            }
            sx+=16;
        }
    }
    // Hardware visible area is raw Y=16..239 (256x224).
    for(int y=0;y<NativeHeight;++y)std::copy_n(raw_.begin()+(y+16)*256,256,framebuffer_.begin()+y*256);
    dirty_=false;
}
}
