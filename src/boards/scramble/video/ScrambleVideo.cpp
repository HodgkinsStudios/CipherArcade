#include "ScrambleVideo.h"
#include <algorithm>

namespace board_scramble {
namespace {
inline u32 rgb(u8 r,u8 g,u8 b){ return 0xff000000u|(u32(r)<<16)|(u32(g)<<8)|b; }
inline u8 roundedWeight(double a,double b=0.0,double c=0.0){
    const int v=static_cast<int>(a+b+c+0.5);
    return static_cast<u8>(std::max(0,std::min(255,v)));
}
}

ScrambleVideo::ScrambleVideo():rawFramebuffer_(256*224,0xff000000u),framebuffer_(NativeWidth*NativeHeight,0xff000000u){ reset(); }
void ScrambleVideo::reset(){
    gfx_.fill(0); prom_.fill(0); charPixels_.fill(0); spritePixels_.fill(0);
    rebuildPalette(); rebuildStars();
    std::fill(rawFramebuffer_.begin(),rawFramebuffer_.end(),0xff000000u);
    std::fill(framebuffer_.begin(),framebuffer_.end(),0xff000000u);
}
void ScrambleVideo::setROM(const std::array<u8,0x1000>& g,const std::array<u8,0x20>& p){
    gfx_=g; prom_=p; rebuildPalette(); rebuildStars(); rebuildDecodedGfx();
}

void ScrambleVideo::rebuildPalette(){
    // Current MAME's schematic-derived Galaxian palette uses the real
    // 1k/470/220 resistor network, a 470-ohm pulldown and RGB_MAXIMUM=224.
    // These are the resulting autoscaled resistor weights from resnet.cpp.
    static const double r0=29.192840955515475;
    static const double r1=62.112427532006954;
    static const double r2=132.69473151247757;
    static const double b0=69.17003742879791;
    static const double b1=147.77235265185246;
    for(int i=0;i<32;++i){
        const u8 d=prom_[i];
        const u8 r=roundedWeight((d&0x01)?r0:0.0,(d&0x02)?r1:0.0,(d&0x04)?r2:0.0);
        const u8 g=roundedWeight((d&0x08)?r0:0.0,(d&0x10)?r1:0.0,(d&0x20)?r2:0.0);
        const u8 b=roundedWeight((d&0x40)?b0:0.0,(d&0x80)?b1:0.0);
        palette_[i]=rgb(r,g,b);
    }

    // Modern Galaxian star DAC approximation: 150/100-ohm sources compressed
    // into the 194..255 headroom left above the normal 224-level palette.
    static const u8 starMap[4]={0,194,214,255};
    for(int i=0;i<64;++i){
        const int ri=(((i>>4)&1)<<1)|((i>>5)&1); // bit5=150R, bit4=100R
        const int gi=(((i>>2)&1)<<1)|((i>>3)&1); // bit3=150R, bit2=100R
        const int bi=(((i>>0)&1)<<1)|((i>>1)&1); // bit1=150R, bit0=100R
        starPalette_[i]=rgb(starMap[ri],starMap[gi],starMap[bi]);
    }
}

void ScrambleVideo::rebuildStars(){
    // Schematic-derived 17-bit star LFSR. Scramble's stars are fixed in place
    // (the blink circuit masks them); each logical 6 MHz pixel consumes two
    // asymmetric RNG clocks. We collapse MAME's 3x horizontal timing scale
    // back to the frontend's one logical pixel while retaining both candidates.
    static const int Period=(1<<17)-1;
    std::vector<u8> rng(static_cast<std::size_t>(Period));
    u32 shift=0;
    for(int i=0;i<Period;++i){
        const bool enabled=(shift&0x1fe01u)==0x1fe00u;
        const u8 color=static_cast<u8>((~shift&0x1f8u)>>3);
        rng[static_cast<std::size_t>(i)]=static_cast<u8>(color|(enabled?0x80:0));
        shift=(shift>>1)|(((((shift>>12)^~shift)&1u))<<16);
    }

    stars_.clear();
    stars_.reserve(300);
    for(int y=0;y<256;++y){
        int off=(y*512)%Period;
        for(int x=0;x<256;++x){
            const bool gate=((y^(x>>3))&1)!=0;
            for(int clock=0;clock<2;++clock){
                const u8 star=rng[static_cast<std::size_t>(off)];
                if(++off>=Period)off=0;
                if(gate && (star&0x80) && (star&0x3f))
                    stars_.push_back(Star{static_cast<u16>(x),static_cast<u8>(y),static_cast<u8>(star&0x3f)});
            }
        }
    }
}

void ScrambleVideo::rebuildDecodedGfx(){
    // Scramble char/sprite layout: two separated 0x800-byte bitplanes.
    for(int code=0;code<256;++code){
        for(int y=0;y<8;++y){
            const int o=code*8+y;
            const u8 p0=gfx_[o], p1=gfx_[0x800+o];
            for(int x=0;x<8;++x){
                const int bit=7-x;
                // MAME's gfx_element decoder assigns plane 0 the highest pen bit.
                // With Scramble's region ordering, c2.5f (first half) is pen bit 1
                // and c1.5h (second half) is pen bit 0.
                charPixels_[code*64+y*8+x]=static_cast<u8>((((p0>>bit)&1)<<1)|((p1>>bit)&1));
            }
        }
    }
    for(int code=0;code<64;++code){
        for(int y=0;y<16;++y){
            for(int x=0;x<16;++x){
                int byteOff=(y<8)?y:(16+y-8);
                const int bitx=(x<8)?x:(x-8);
                if(x>=8)byteOff+=8;
                const int o=code*32+byteOff;
                const int bit=7-bitx;
                spritePixels_[code*256+y*16+x]=static_cast<u8>((((gfx_[o]>>bit)&1)<<1)|((gfx_[0x800+o]>>bit)&1));
            }
        }
    }
}

inline void ScrambleVideo::put(int x,int rawY,u32 c){
    if(static_cast<unsigned>(x)>=256u || rawY<16 || rawY>239)return;
    rawFramebuffer_[static_cast<std::size_t>(rawY-16)*256+static_cast<unsigned>(x)]=c;
}
void ScrambleVideo::rotateToDisplay(){
    for(int y=0;y<224;++y){
        const u32* src=&rawFramebuffer_[static_cast<std::size_t>(y)*256];
        for(int x=0;x<256;++x){
            const int dx=223-y,dy=x; // MAME ROT90
            framebuffer_[static_cast<std::size_t>(dy)*NativeWidth+dx]=src[x];
        }
    }
}

void ScrambleVideo::render(const std::array<u8,0x400>& video,const std::array<u8,0x40>& attr,
                           const std::array<u8,0x20>& sprites,const std::array<u8,0x20>& bullets,
                           bool flipX,bool flipY,bool starsEnable,bool backgroundEnable,u64 frame){
    // Parent Scramble's 0x6803 latch enables a 390-ohm blue background path.
    std::fill(rawFramebuffer_.begin(),rawFramebuffer_.end(),backgroundEnable?rgb(0,0,0x56):rgb(0,0,0));

    // 555 astable: Ra=100k, Rb=10k, C=10uF => ~831.6ms per blink state.
    if(starsEnable){
        const unsigned blink=static_cast<unsigned>(((frame*165000ull)/8316000ull)&3ull);
        for(const Star& s:stars_){
            if(blink==0 && !(s.c&0x20))continue;
            if(blink==1 && !(s.c&0x08))continue;
            if(blink==2 && !(s.y&0x02))continue;
            // Scramble's star path is not passed through the tile/sprite flip latches.
            put(s.x,s.y,starPalette_[s.c]);
        }
    }

    // 32x32 transparent tilemap with independent vertical scroll per column.
    for(int sy=16;sy<240;++sy){
        for(int sx=0;sx<256;++sx){
            const int rx=flipX?255-sx:sx;
            const int ry=flipY?255-sy:sy;
            const int col=rx>>3;
            const int srcY=(ry+attr[col*2])&255;
            const int row=srcY>>3;
            const u8 code=video[row*32+col];
            const u8 pen=charPixels_[code*64+(srcY&7)*8+(rx&7)];
            if(pen){
                const u8 color=attr[col*2+1]&7;
                put(sx,sy,palette_[(color<<2)|pen]);
            }
        }
    }

    // Eight sprites. Hardware line-buffer priority gives lower numbered
    // sprites priority, so render from 7 down to 0. First three compare Y-1.
    for(int slot=7;slot>=0;--slot){
        const u8* b=&sprites[slot*4];
        const u8 adjustedBase=static_cast<u8>(b[0]-((slot<3)?1:0));
        u8 sy=static_cast<u8>(240-adjustedBase);
        u8 sx=static_cast<u8>(b[3]+1);
        const u8 code=b[1]&0x3f;
        bool fx=(b[1]&0x40)!=0,fy=(b[1]&0x80)!=0;
        const u8 color=b[2]&7;
        if(flipX){sx=static_cast<u8>(240-sx);fx=!fx;}
        if(flipY){sy=static_cast<u8>(240-sy);fy=!fy;}

        const int baseX=sx,baseY=sy;
        for(int y=0;y<16;++y){
            const int py=fy?15-y:y;
            const int outy=baseY+y;
            for(int x=0;x<16;++x){
                const int outx=baseX+x;
                // 16 pixels are hard-clipped by the hardware line buffer; +1
                // is the well-documented sprite/tile horizontal offset.
                if((!flipX&&outx<17)||(flipX&&outx>238))continue;
                const int px=fx?15-x:x;
                const u8 pen=spritePixels_[code*256+py*16+px];
                if(pen)put(outx,outy,palette_[(color<<2)|pen]);
            }
        }
    }

    // Shell/missile generator. The hardware selects at most one shell plus the
    // slot-7 missile on each scanline; simply drawing all eight object entries
    // would give the wrong priority if two entries compare on the same line.
    // Scramble uses the same two-pixel yellow renderer for either selected
    // output, and the bullet layer is generated after sprites.
    const u32 yellow=rgb(0xff,0xff,0x00);
    for(int y=16;y<240;++y){
        int shell=-1,missile=-1;
        const u8 effFirst=static_cast<u8>(flipY?((y-1)^255):(y-1));
        for(int slot=0;slot<3;++slot)
            if(static_cast<u8>(bullets[slot*4+1]+effFirst)==0xff)shell=slot;

        const u8 effRest=static_cast<u8>(flipY?(y^255):y);
        for(int slot=3;slot<8;++slot){
            if(static_cast<u8>(bullets[slot*4+1]+effRest)!=0xff)continue;
            if(slot==7)missile=slot;else shell=slot;
        }

        const int selected[2]={shell,missile};
        for(int which=0;which<2;++which){
            const int slot=selected[which];
            if(slot<0)continue;
            const int x0=255-bullets[slot*4+3];
            put(x0-5,y,yellow);
            put(x0-6,y,yellow);
        }
    }

    rotateToDisplay();
}
} // namespace board_scramble
