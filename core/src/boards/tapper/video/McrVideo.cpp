#include "McrVideo.h"
#include <algorithm>
namespace board_tapper {
McrVideo::McrVideo():fb_(NativeWidth*NativeHeight,0xff000000u),pri_(NativeWidth*NativeHeight,0){reset(true);}
void McrVideo::reset(bool cold){if(cold){palram_.fill(0);palette_.fill(0xff000000u);}std::fill(fb_.begin(),fb_.end(),0xff000000u);std::fill(pri_.begin(),pri_.end(),0);}
u8 McrVideo::bit(const std::vector<u8>& r,std::size_t b){return b/8<r.size()?((r[b/8]>>(7-(b&7)))&1):0;}
void McrVideo::setBackgroundROM(const std::vector<u8>& r){bgrom_=r;decodeBg();}
void McrVideo::setSpriteROM(const std::vector<u8>& r){srom_=r;decodeSprites();}
void McrVideo::decodeBg(){bgpix_.assign(1024*64,0);if(bgrom_.size()<0x8000)return;size_t halfBits=(bgrom_.size()/2)*8;size_t po[4]={halfBits+0,halfBits+1,0,1};for(int c=0;c<1024;++c)for(int y=0;y<8;++y)for(int x=0;x<8;++x){std::size_t base=c*128+y*16+x*2;u8 p=0;for(int pl=0;pl<4;++pl)p|=bit(bgrom_,base+po[pl])<<(3-pl);bgpix_[(c*8+y)*8+x]=p;}}
void McrVideo::decodeSprites(){int elems=srom_.empty()?0:(int)((srom_.size()/4)/128);spix_.assign((size_t)elems*32*32,0);if(!elems)return;size_t fracBits=(srom_.size()/4)*8;for(int c=0;c<elems;++c)for(int y=0;y<32;++y)for(int x=0;x<32;++x){int group=x/8;int in=x%8;int q=in/2;int pair=in&1;size_t xo=(size_t)q*fracBits+(size_t)group*8+(size_t)pair*4;std::size_t base=(size_t)c*1024+y*32+xo;u8 p=0;for(int pl=0;pl<4;++pl)p|=bit(srom_,base+pl)<<(3-pl);spix_[((size_t)c*32+y)*32+x]=p;}}
void McrVideo::paletteWrite(u8 o,u8 v){palram_[o&0x7f]=v;int idx=(o&0x7f)/2;int data=v|((o&1)?0x100:0);u8 r=pal3((data>>6)&7),g=pal3(data&7),b=pal3((data>>3)&7);palette_[idx]=0xff000000u|(u32(r)<<16)|(u32(g)<<8)|b;}
void McrVideo::render(const std::array<u8,0x800>& vr,const std::array<u8,0x200>& sr,bool flip){
    std::fill(fb_.begin(),fb_.end(),0xff000000u);
    std::fill(pri_.begin(),pri_.end(),0);

    // 91490 background tiles are decoded as 8x8 pixels and the MCR graphics
    // decode expands them 2x in each axis.  The normal upright path writes
    // each source pixel as one 2x2 block, avoiding divisions in the hot loop.
    if(!flip){
        for(int ty=0;ty<30;++ty){
            const int baseY=ty*16;
            for(int tx=0;tx<32;++tx){
                const int ti=ty*32+tx;
                const u16 d=vr[ti*2]|(u16(vr[ti*2+1])<<8);
                const int code=d&0x3ff;
                const int colorBase=((d>>12)&3)<<4;
                const u8 priority=static_cast<u8>(((d>>14)&3)<<4);
                const bool fx=(d&0x400)!=0,fy=(d&0x800)!=0;
                const int baseX=tx*16;
                for(int py=0;py<8;++py){
                    const int sy=fy?(7-py):py;
                    const u8* src=bgpix_.empty()?nullptr:&bgpix_[(code*8+sy)*8];
                    u32* row0=&fb_[(baseY+py*2)*NativeWidth+baseX];
                    u32* row1=row0+NativeWidth;
                    u8* pri0=&pri_[(baseY+py*2)*NativeWidth+baseX];
                    u8* pri1=pri0+NativeWidth;
                    for(int px=0;px<8;++px){
                        const int sx=fx?(7-px):px;
                        const u8 pen=src?src[sx]:0;
                        const u32 pixel=palette_[colorBase|pen];
                        const int dx=px*2;
                        row0[dx]=row0[dx+1]=row1[dx]=row1[dx+1]=pixel;
                        pri0[dx]=pri0[dx+1]=pri1[dx]=pri1[dx+1]=priority;
                    }
                }
            }
        }
    }else{
        // Cocktail mode is uncommon and kept straightforward to make the
        // exact 511-X / 479-Y board transform obvious.
        for(int ty=0;ty<30;++ty)for(int tx=0;tx<32;++tx){
            const int ti=ty*32+tx;
            const u16 d=vr[ti*2]|(u16(vr[ti*2+1])<<8);
            const int code=d&0x3ff,color=(d>>12)&3,cat=(d>>14)&3;
            const bool fx=(d&0x400)!=0,fy=(d&0x800)!=0;
            for(int py=0;py<16;++py)for(int px=0;px<16;++px){
                const int sx=fx?(7-px/2):(px/2),sy=fy?(7-py/2):(py/2);
                const u8 pen=bgpix_.empty()?0:bgpix_[((code*8+sy)*8)+sx];
                const int X=511-(tx*16+px),Y=479-(ty*16+py);
                const size_t di=static_cast<size_t>(Y)*NativeWidth+X;
                fb_[di]=palette_[(color<<4)|pen];
                pri_[di]=static_cast<u8>(cat<<4);
            }
        }
    }

    const int elems=srom_.empty()?0:(int)((srom_.size()/4)/128);
    if(!elems)return;
    for(int off=0x1fc;off>=0;off-=4){
        const int code=(sr[off+2]+256*((sr[off+1]>>3)&1))%elems;
        const int color=((~sr[off+1]&3)<<4)&0x30;
        int hf=(sr[off+1]&0x10)?31:0,vf=(sr[off+1]&0x20)?31:0;
        int sx=(int(sr[off+3])-3)*2;
        int sy=(241-int(sr[off]))*2;
        if(flip){hf^=31;vf^=31;sx=480-sx;sy=452-sy;}
        sx&=511;sy&=511;
        for(int y=0;y<32;++y,sy=(sy+1)&511){
            if(sy<2||sy>=480)continue;
            const u8* src=&spix_[((size_t)code*32+(y^vf))*32];
            u32* dst=&fb_[static_cast<size_t>(sy)*NativeWidth];
            u8* priority=&pri_[static_cast<size_t>(sy)*NativeWidth];
            for(int x=0;x<32;++x){
                const int xx=(sx+x)&511;
                if(priority[xx]==0xff)continue;
                const u8 sp=src[x^hf];
                const int pix=color|sp;
                if(pix&0x0f){
                    priority[xx]=0xff;
                    if(pix&7)dst[xx]=palette_[pix&0x3f];
                }
            }
        }
    }
}
}
