#include "GalagaVideo.h"
#include <algorithm>
namespace board_galaga {
namespace { u32 rgb(int r,int g,int b){ return (static_cast<u32>(r)<<16)|(static_cast<u32>(g)<<8)|static_cast<u32>(b); } }
GalagaVideo::GalagaVideo(): raw_(288*224,0), framebuffer_(NativeWidth*NativeHeight,0) { reset(); }
void GalagaVideo::reset(){
    starLfsr_ = 0x7fff;
    starPreCycles_ = 22 * 256;
    starPostCycles_ = 10 * 256;
    starSetA_ = 0;
    starSetB_ = 2;
    starEnabled_ = false;
    std::fill(raw_.begin(),raw_.end(),0);
    std::fill(framebuffer_.begin(),framebuffer_.end(),0);
}
void GalagaVideo::setRoms(const std::vector<u8>& ch,const std::vector<u8>& sp,const std::vector<u8>& pal,const std::vector<u8>& cl,const std::vector<u8>& sl){
    chars_=ch; sprites_=sp; charLookup_=cl; spriteLookup_=sl;
    decodeGraphics();
    for(int i=0;i<32;i++){
        u8 v=i<(int)pal.size()?pal[i]:0; int r=0x21*((v>>0)&1)+0x47*((v>>1)&1)+0x97*((v>>2)&1);
        int g=0x21*((v>>3)&1)+0x47*((v>>4)&1)+0x97*((v>>5)&1);
        int b=0x51*((v>>6)&1)+0xae*((v>>7)&1); palette_[i]=rgb(r,g,b);
    }
    static const int rgMap[4]={0x00,0x47,0x97,0xde};
    static const int bMap[4] ={0x00,0x51,0xae,0xff};
    for(int i=0;i<64;i++) starPalette_[i]=rgb(rgMap[(i>>0)&3],rgMap[(i>>2)&3],bMap[(i>>4)&3]);

    // Collapse the character/sprite lookup PROM + indirect palette lookup.
    // This removes two dependent lookups from every rendered source pixel
    // without changing a single emulated pen value.
    const u32 transparent = 0xffffffffu;
    for(int color=0;color<64;++color){
        for(int pen=0;pen<4;++pen){
            const int li=(color*4+pen)&0xff;
            const int ci=charLookup_.empty()?(16+pen):((charLookup_[li]&0x0f)|0x10);
            charPenColor_[static_cast<std::size_t>(color)*4+pen]=(ci==0x1f)?transparent:palette_[ci&31];
            const int si=spriteLookup_.empty()?pen:(spriteLookup_[li]&0x0f);
            spritePenColor_[static_cast<std::size_t>(color)*4+pen]=(si==0x0f)?transparent:palette_[si&31];
        }
    }

}
void GalagaVideo::decodeGraphics(){
    decodedChars_.fill(0);
    decodedSprites_.fill(0);
    graphicsDecodeValid_=false;

    // Galaga character layout (MAME charlayout_2bpp):
    //   planes {0,4}
    //   X {64,65,66,67, 0,1,2,3}
    //   Y {0,8,16,...,56}
    //   character increment 128 bits (16 bytes)
    // MAME bit offsets are numbered from D7 toward D0 within each byte.
    if(chars_.size()>=0x1000){
        for(int code=0;code<256;++code){
            const std::size_t base=static_cast<std::size_t>(code)*16;
            for(int y=0;y<8;++y){
                for(int x=0;x<8;++x){
                    const int xoff=(x<4)?(64+x):(x-4);
                    const int bitpos=xoff+y*8;
                    const u8 v=chars_[base+static_cast<std::size_t>(bitpos>>3)];
                    const int bit=bitpos&7;
                    const u8 pen=static_cast<u8>(((v>>(7-bit))&1)|(((v>>(7-(bit+4)))&1)<<1));
                    decodedChars_[static_cast<std::size_t>(code)*64+static_cast<std::size_t>(y)*8+x]=pen;
                }
            }
        }
    }

    // Galaga sprite layout (MAME spritelayout_galaga):
    //   planes {0,4}
    //   X groups at 0,64,128,192 bits
    //   Y 0..7 then 256..263 bits
    //   sprite increment 512 bits (64 bytes)
    if(sprites_.size()>=0x2000){
        for(int code=0;code<128;++code){
            const std::size_t base=static_cast<std::size_t>(code)*64;
            for(int y=0;y<16;++y){
                for(int x=0;x<16;++x){
                    const int xoff=(x/4)*64+(x&3);
                    const int yoff=(y<8)?y*8:(256+(y-8)*8);
                    const int bitpos=xoff+yoff;
                    const u8 v=sprites_[base+static_cast<std::size_t>(bitpos>>3)];
                    const int bit=bitpos&7;
                    const u8 pen=static_cast<u8>(((v>>(7-bit))&1)|(((v>>(7-(bit+4)))&1)<<1));
                    decodedSprites_[static_cast<std::size_t>(code)*256+static_cast<std::size_t>(y)*16+x]=pen;
                }
            }
        }
    }

    // Deterministic layout guard for the supported Rev. B graphics ROMs.
    // These FNV-1a signatures are over decoded 2-bpp pen values, not the raw
    // ROM bytes, so accidentally restoring the old LSB-first interpretation
    // fails immediately even though the source ROM CRCs still pass.
    auto fnv=[](const u8* data,std::size_t size)->u64{
        u64 h=1469598103934665603ULL;
        for(std::size_t i=0;i<size;++i){h^=data[i];h*=1099511628211ULL;}
        return h;
    };
    const u64 charSignature=fnv(decodedChars_.data(),decodedChars_.size());
    const u64 spriteSignature=fnv(decodedSprites_.data(),decodedSprites_.size());
    graphicsDecodeValid_=(charSignature==0x9193a804003c17cbULL &&
                          spriteSignature==0xb8ba02294864c4beULL);
}

u8 GalagaVideo::charPen(int code,int x,int y) const{
    code&=0xff;
    if((unsigned)x>=8u||(unsigned)y>=8u)return 0;
    return decodedChars_[static_cast<std::size_t>(code)*64+static_cast<std::size_t>(y)*8+x];
}

u8 GalagaVideo::spritePen(int code,int x,int y) const{
    code&=0x7f;
    if((unsigned)x>=16u||(unsigned)y>=16u)return 0;
    return decodedSprites_[static_cast<std::size_t>(code)*256+static_cast<std::size_t>(y)*16+x];
}
void GalagaVideo::putRaw(int x,int y,u32 c){ if((unsigned)x<288u && (unsigned)y<224u) raw_[static_cast<std::size_t>(y)*288+x]=c; }
void GalagaVideo::drawSpriteTile(int code,int color,int sx,int sy,bool fx,bool fy){
    code&=0x7f;color&=0x3f;
    // Clip once per tile instead of bounds-testing all 256 source pixels.
    const int x0=std::max(0,-sx),x1=std::min(16,288-sx);
    const int y0=std::max(0,-sy),y1=std::min(16,224-sy);
    if(x0>=x1||y0>=y1)return;
    const u8* src=&decodedSprites_[static_cast<std::size_t>(code)*256];
    const u32* colors=&spritePenColor_[static_cast<std::size_t>(color)*4];
    for(int py=y0;py<y1;++py){
        const int ty=fy?15-py:py;
        u32* dst=&raw_[static_cast<std::size_t>(sy+py)*288+static_cast<std::size_t>(sx+x0)];
        for(int px=x0;px<x1;++px){
            const int tx=fx?15-px:px;
            const u32 c=colors[src[static_cast<std::size_t>(ty)*16+tx]];
            if(c!=0xffffffffu)*dst=c;
            ++dst;
        }
    }
}
void GalagaVideo::advanceStars(const std::array<u8,8>& latch){
    // Namco 05XX: Galaga ties SCROLL_Y low, so only the X divider changes.
    // These cycle offsets are the measured hardware values used by MAME's 05XX model.
    static const int xCycleOffset[8] = {0, 1, 2, 3, -4, -3, -2, -1};
    const int idx = (latch[0]&1) | ((latch[1]&1)<<1) | ((latch[2]&1)<<2);
    starPreCycles_ = 22 * 256 + xCycleOffset[idx];
    starPostCycles_ = 10 * 256;
    starSetA_ = static_cast<u8>(latch[3] & 1);
    starSetB_ = static_cast<u8>((latch[4] & 1) | 2);
    starEnabled_ = (latch[5] & 1) != 0;
    if (!starEnabled_) starLfsr_ = 0x7fff;
}
void GalagaVideo::render(const std::array<u8,0x800>& vr,const std::array<u8,0x400>& r1,const std::array<u8,0x400>& r2,const std::array<u8,0x400>& r3,const std::array<u8,8>& latch){
    std::fill(raw_.begin(),raw_.end(),0);
    if(starEnabled_){
        auto nextLfsr=[](u16 lfsr)->u16{
            const u16 bit=static_cast<u16>(((lfsr>>0)^(lfsr>>3)^(lfsr>>5)^(lfsr>>10))&1);
            return static_cast<u16>((lfsr>>1)|(bit<<15));
        };
        for(int i=0;i<starPreCycles_;++i) starLfsr_=nextLfsr(starLfsr_);
        for(int y=0;y<224;++y){
            for(int x=16;x<272;++x){
                if((starLfsr_&0xfa14)==0x7800){
                    const u8 set=static_cast<u8>(((starLfsr_>>9)&0x02)|((starLfsr_>>8)&0x01));
                    if(set==starSetA_ || set==starSetB_){
                        u8 color=static_cast<u8>((starLfsr_>>5)&0x07);
                        color|=static_cast<u8>((starLfsr_<<3)&0x18);
                        color|=static_cast<u8>((starLfsr_<<2)&0x20);
                        color=static_cast<u8>((~color)&0x3f);
                        raw_[static_cast<std::size_t>(y)*288+static_cast<std::size_t>(x)]=starPalette_[color];
                    }
                }
                starLfsr_=nextLfsr(starLfsr_);
            }
        }
        for(int i=0;i<starPostCycles_;++i) starLfsr_=nextLfsr(starLfsr_);
    }
    for(int off=0;off<0x80;off+=2){ int code=r1[0x380+off]&0x7f,color=r1[0x381+off]&0x3f; int sx=r2[0x381+off]-40+0x100*(r3[0x381+off]&3); int sy=256-r2[0x380+off]+1;
        bool fx=(r3[0x380+off]&1)!=0, fy=(r3[0x380+off]&2)!=0; int sizex=(r3[0x380+off]&4)?1:0,sizey=(r3[0x380+off]&8)?1:0; sy-=16*sizey; sy=(sy&255)-32;
        if(latch[7]&1){fx=!fx;fy=!fy;} static const int go[2][2]={{0,1},{2,3}};
        for(int y=0;y<=sizey;y++)for(int x=0;x<=sizex;x++){ int yy=y^(sizey*(fy?1:0)),xx=x^(sizex*(fx?1:0)); drawSpriteTile(code+go[yy][xx],color,sx+16*x,sy+16*y,fx,fy); }
    }
    const bool flipScreen=(latch[7]&1)!=0;
    for(int row=0;row<28;row++)for(int col=0;col<36;col++){
        int rr=row+2,cc=(col-2)&0x3f;
        int ti=(cc&0x20)?(rr+((cc&0x1f)<<5)):(cc+(rr<<5));
        ti&=0x3ff;
        const int code=(vr[ti]&0x7f)|(flipScreen?0x80:0);
        const int color=vr[ti+0x400]&0x3f;
        const u8* src=&decodedChars_[static_cast<std::size_t>(code)*64];
        const u32* colors=&charPenColor_[static_cast<std::size_t>(color)*4];
        for(int py=0;py<8;++py){
            if(!flipScreen){
                u32* dst=&raw_[static_cast<std::size_t>(row*8+py)*288+static_cast<std::size_t>(col*8)];
                const u8* srow=src+static_cast<std::size_t>(py)*8;
                for(int px=0;px<8;++px){const u32 c=colors[srow[px]];if(c!=0xffffffffu)dst[px]=c;}
            }else{
                // The selected 0x80 character bank is already X-flipped.
                // The local source X reversal cancels the tilemap's global X
                // pixel flip while global tile position/Y flip remains.
                const int dy=223-(row*8+py);
                u32* dst=&raw_[static_cast<std::size_t>(dy)*288+static_cast<std::size_t>(287-col*8-7)];
                const u8* srow=src+static_cast<std::size_t>(py)*8;
                for(int px=0;px<8;++px){const u32 c=colors[srow[7-px]];if(c!=0xffffffffu)dst[7-px]=c;}
            }
        }
    }
    rotateRaw();
}
void GalagaVideo::rotateRaw(){ // MAME ROT90: raw 288x224 -> portrait 224x288
    for(int y=0;y<224;++y){
        const u32* src=&raw_[static_cast<std::size_t>(y)*288];
        u32* dst=&framebuffer_[static_cast<std::size_t>(223-y)];
        for(int x=0;x<288;++x){*dst=src[x];dst+=NativeWidth;}
    }
}
}
