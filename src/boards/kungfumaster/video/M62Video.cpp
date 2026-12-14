#include "M62Video.h"
#include "../core/Timing.h"
#include <algorithm>

namespace board_kungfumaster {
namespace {
inline u8 bitAt(const std::vector<u8>& d,std::size_t base,int bitoff){
    const std::size_t bi=base+static_cast<std::size_t>(bitoff>>3);
    if(bi>=d.size()) return 0;
    return (d[bi] & static_cast<u8>(0x80u>>(bitoff&7))) ? 1:0;
}
inline int wrap512(int x){ return x & 0x1ff; }
inline u8 clampByte(int v){ return static_cast<u8>(std::max(0,std::min(255,v))); }

// M62 palette network as documented by the board schematic and implemented by
// MAME's RES_NET_VCC_5V | RES_NET_VIN_TTL_OUT path.  A TTL high is modelled as
// 4.0 V through ~50 ohms of output resistance, a TTL low as 0.05 V, and the
// color node has the board's 470 ohm pulldown.  PROM bit 0..3 drive
// 2.2k/1k/470/220 ohm resistors respectively.
inline u8 m62PromNibbleToGun(u8 nibble){
    static const double r[4]={2200.0,1000.0,470.0,220.0};
    double conductance=1.0/470.0; // pulldown to ground
    double current=0.0;
    for(int bit=0;bit<4;++bit){
        if(nibble & (1u<<bit)){
            const double rr=r[bit]+50.0;
            conductance += 1.0/rr;
            current += 4.0/rr;
        }else{
            conductance += 1.0/r[bit];
            current += 0.05/r[bit];
        }
    }
    const double volts=current/conductance;
    return clampByte(static_cast<int>(volts*(255.0/5.0)+0.4));
}
}

u32 M62Video::makeColor(u8 r,u8 g,u8 b){ return 0xff000000u|(u32(r)<<16)|(u32(g)<<8)|u32(b); }

M62Video::M62Video():flip_screen_(false),dirty_(true),framebuffer_(NativeWidth*NativeHeight,0xff000000u){
    tile_palette_.fill(0xff000000u);
    sprite_palette_.fill(0xff000000u);
}

void M62Video::reset(){
    flip_screen_=false;
    dirty_=true;
    std::fill(framebuffer_.begin(),framebuffer_.end(),0xff000000u);
}

void M62Video::setTileROM(const std::vector<u8>& v){ tile_rom_=v; rebuildGraphics(); }
void M62Video::setSpriteROM(const std::vector<u8>& v){ sprite_rom_=v; rebuildGraphics(); }
void M62Video::setSpriteHeightPROM(const std::vector<u8>& v){ height_prom_=v; }
void M62Video::setTileColorPROM(const std::vector<u8>& v){ tile_prom_=v; rebuildPalettes(); }
void M62Video::setSpriteColorPROM(const std::vector<u8>& v){ sprite_prom_=v; rebuildPalettes(); }

void M62Video::rebuildGraphics(){
    tiles_.assign(1024*64,0);
    sprites_.assign(1024*256,0);

    // MAME gfx_8x8x3_planar: plane offsets are 2/3,1/3,0/3, but gfx_element
    // assigns planeoffset[0] to the MOST-significant decoded pen bit.  Thus
    // the final third contributes pen bit 2 (value 4), the middle third bit 1
    // (value 2), and the first third bit 0 (value 1).  Reversing bit 0/2 keeps
    // shapes intact but selects the wrong color within every 8-pen group.
    if(tile_rom_.size()>=0x6000){
        for(int c=0;c<1024;++c){
            const std::size_t dstBase=static_cast<std::size_t>(c)*64;
            for(int y=0;y<8;++y) for(int x=0;x<8;++x){
                const int b=c*64+y*8+x;
                u8 p=0;
                p|=bitAt(tile_rom_,0x4000,b)<<2;
                p|=bitAt(tile_rom_,0x2000,b)<<1;
                p|=bitAt(tile_rom_,0x0000,b)<<0;
                tiles_[dstBase+y*8+x]=p;
            }
        }
    }

    // M62 16x16 sprite layout, 3 planar bits and the two 8-pixel halves
    // separated by 16 bytes in each 32-byte plane character.
    if(sprite_rom_.size()>=0x18000){
        for(int c=0;c<1024;++c){
            const std::size_t dstBase=static_cast<std::size_t>(c)*256;
            for(int y=0;y<16;++y) for(int x=0;x<16;++x){
                const int xoff=x<8?x:(16*8+(x-8));
                const int bo=c*32*8+y*8+xoff;
                u8 p=0;
                p|=bitAt(sprite_rom_,0x10000,bo)<<2;
                p|=bitAt(sprite_rom_,0x08000,bo)<<1;
                p|=bitAt(sprite_rom_,0x00000,bo)<<0;
                sprites_[dstBase+y*16+x]=p;
            }
        }
    }
    dirty_=true;
}

void M62Video::rebuildPalettes(){
    // Kung-Fu Master has separate 256x4 R/G/B PROMs for tiles and sprites.
    // Compute both resistor-network palettes first, then apply the single
    // luminance-derived contrast factor used by the M62 driver.
    struct RGB { int r,g,b; };
    std::array<RGB,256> traw{},sraw{};

    auto decode=[](const std::vector<u8>& p,std::array<RGB,256>& raw){
        raw.fill({0,0,0});
        if(p.size()<0x300) return;
        for(int i=0;i<256;++i){
            raw[i].r=m62PromNibbleToGun(p[static_cast<std::size_t>(i)]&0x0f);
            raw[i].g=m62PromNibbleToGun(p[0x100u+static_cast<std::size_t>(i)]&0x0f);
            raw[i].b=m62PromNibbleToGun(p[0x200u+static_cast<std::size_t>(i)]&0x0f);
        }
    };
    decode(tile_prom_,traw);
    decode(sprite_prom_,sraw);

    u32 ymax=1;
    auto findMax=[&](const std::array<RGB,256>& raw){
        for(const RGB& c:raw){
            const u32 y=static_cast<u32>(299*c.r+587*c.g+114*c.b);
            ymax=std::max(ymax,y);
        }
    };
    findMax(traw);
    findMax(sraw);
    // MAME stores per-pen contrast as float and rgb_t::clamp takes an int32_t,
    // so the positive channel*contrast product is truncated rather than rounded.
    // Match that last quantization step exactly instead of introducing a +/-1 LSB
    // difference with std::lround().
    const float contrast=static_cast<float>(255000.0/static_cast<double>(ymax));

    auto finish=[&](const std::array<RGB,256>& raw,std::array<u32,256>& out){
        for(int i=0;i<256;++i){
            const u8 r=clampByte(static_cast<int>(static_cast<float>(raw[i].r)*contrast));
            const u8 g=clampByte(static_cast<int>(static_cast<float>(raw[i].g)*contrast));
            const u8 b=clampByte(static_cast<int>(static_cast<float>(raw[i].b)*contrast));
            out[i]=makeColor(r,g,b);
        }
    };
    finish(traw,tile_palette_);
    finish(sraw,sprite_palette_);
    dirty_=true;
}

void M62Video::drawTileLayer(const std::array<u8,0x1000>& ram,u16 hscroll,int category){
    // Process runs within a source tile.  This preserves pixel-accurate
    // arbitrary scrolling while avoiding tile RAM/category/code calculations
    // for every individual pixel.
    for(int sy=0;sy<256;++sy){
        const int row=sy>>3;
        const int tileY=sy&7;
        const int scroll=(row<6)?0:int(hscroll);
        int sx=0;
        while(sx<256){
            const int world=wrap512(sx+M62Timing::VisibleXStart+scroll);
            const int srcX=world&7;
            const int run=std::min(8-srcX,256-sx);
            const int col=world>>3;
            const int idx=row*64+col;
            const u8 attr=ram[0x800+idx];
            const int cat=(row<6 || ((attr&0x1f)>>1)>0x0c)?1:0;
            if(cat==category){
                const int code=(ram[idx] | ((attr&0xc0)<<2))&0x3ff;
                const u8* src=&tiles_[static_cast<std::size_t>(code)*64+tileY*8];
                const u32* pal=&tile_palette_[(attr&0x1f)<<3];
                if(!flip_screen_){
                    u32* dst=&framebuffer_[static_cast<std::size_t>(sy)*256+sx];
                    if(attr&0x20){
                        for(int n=0;n<run;++n) dst[n]=pal[src[7-(srcX+n)]&7];
                    }else{
                        for(int n=0;n<run;++n) dst[n]=pal[src[srcX+n]&7];
                    }
                }else{
                    const int dy=255-sy;
                    if(attr&0x20){
                        for(int n=0;n<run;++n) framebuffer_[static_cast<std::size_t>(dy)*256+(255-(sx+n))]=pal[src[7-(srcX+n)]&7];
                    }else{
                        for(int n=0;n<run;++n) framebuffer_[static_cast<std::size_t>(dy)*256+(255-(sx+n))]=pal[src[srcX+n]&7];
                    }
                }
            }
            sx+=run;
        }
    }
}

void M62Video::drawOneSprite(int code,int color,int sx,int sy,bool fx,bool fy){
    const u8* src=&sprites_[static_cast<std::size_t>(code&0x3ff)*256];
    const u32* pal=&sprite_palette_[(color&0x1f)<<3];
    for(int py=0;py<16;++py){
        const int qy=fy?15-py:py;
        for(int px=0;px<16;++px){
            const int qx=fx?15-px:px;
            const u8 pen=src[qy*16+qx];
            if(pen==0) continue;
            const int mx=sx+px,my=sy+py;
            if(mx<128||mx>=384||my<0||my>=256) continue;
            framebuffer_[static_cast<std::size_t>(my)*256+(mx-128)]=pal[pen&7];
        }
    }
}

void M62Video::drawSprites(const std::array<u8,0x100>& ram){
    for(int off=0;off<0x100;off+=8){
        int code=ram[off+4]+((ram[off+5]&7)<<8);
        const int col=ram[off]&0x1f;
        int sx=256*(ram[off+7]&1)+ram[off+6];
        int sy=256+128-15-(256*(ram[off+3]&1)+ram[off+2]);
        bool fx=(ram[off+5]&0x40)!=0;
        bool fy=(ram[off+5]&0x80)!=0;
        int i=(height_prom_.size()>=32)?height_prom_[(code>>5)&0x1f]:0;
        if(i==1){ code&=~1; sy-=16; }
        else if(i==2){ i=3; code&=~3; sy-=48; }
        else i=0;
        if(flip_screen_){
            sx=496-sx;
            sy=242-i*16-sy;
            fx=!fx;
            fy=!fy;
        }
        int incr=1;
        if(fy){ incr=-1; code+=i; }
        do{
            drawOneSprite(code+i*incr,col,sx,sy+16*i,fx,fy);
            --i;
        }while(i>=0);
    }
}

void M62Video::renderFrame(const std::array<u8,0x1000>& ram,const std::array<u8,0x100>& spr,u16 hscroll){
    // Category 0 is the background, sprites are next, then category 1 tiles
    // cover sprites.  This is Kung-Fu Master's M62 priority PAL behavior.
    drawTileLayer(ram,hscroll,0);
    drawSprites(spr);
    drawTileLayer(ram,hscroll,1);
    dirty_=false;
}
}
