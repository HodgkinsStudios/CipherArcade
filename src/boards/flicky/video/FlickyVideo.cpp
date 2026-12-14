#include "FlickyVideo.h"
#include <algorithm>
namespace board_flicky {
namespace {
// Exact integer results produced by System 1's measured resistor networks
// (995/495/250 ohm R/G, 495/250 ohm B) using MAME's autoscaled rounding.
const u8 kRgLevel[8] = {0,36,73,110,145,182,219,255};
const u8 kBLevel[4]  = {0,86,169,255};
}

FlickyVideo::FlickyVideo()
    : decoded_tiles_(2048*64,0), sprite_bitmap_(NativeWidth*NativeHeight,0),
      framebuffer_(NativeWidth*NativeHeight,0xff000000u), video_mode_(0),
      dirty_(true), next_scanline_(0) {
    tile_page_pixels_[0].assign(256*256,0);
    tile_page_pixels_[1].assign(256*256,0);
    tile_dirty_.fill(1);
}

void FlickyVideo::reset(){
    video_mode_=0; dirty_=true; next_scanline_=0;
    tile_dirty_.fill(1);
    std::fill(tile_page_pixels_[0].begin(),tile_page_pixels_[0].end(),0);
    std::fill(tile_page_pixels_[1].begin(),tile_page_pixels_[1].end(),0);
    std::fill(sprite_bitmap_.begin(),sprite_bitmap_.end(),0);
    std::fill(framebuffer_.begin(),framebuffer_.end(),0xff000000u);
}

void FlickyVideo::beginFrame(){next_scanline_=0;dirty_=true;}

void FlickyVideo::setTileROM(const std::vector<u8>&v){tiles_=v;decodeTileROM();tile_dirty_.fill(1);dirty_=true;}
void FlickyVideo::setSpriteROM(const std::vector<u8>&v){sprites_=v;dirty_=true;}
void FlickyVideo::setLookupPROM(const std::vector<u8>&v){lookup_=v;dirty_=true;}

u32 FlickyVideo::rgbFromPaletteByte(u8 v){
    const u32 r=kRgLevel[v&7];
    const u32 g=kRgLevel[(v>>3)&7];
    const u32 b=kBLevel[(v>>6)&3];
    return 0xff000000u|(r<<16)|(g<<8)|b;
}

void FlickyVideo::decodeTileROM(){
    std::fill(decoded_tiles_.begin(),decoded_tiles_.end(),0);
    if(tiles_.size()<0xc000)return;
    for(unsigned code=0;code<2048;++code){
        for(unsigned py=0;py<8;++py){
            const unsigned off=code*8+py;
            const u8 p0=tiles_[off],p1=tiles_[0x4000+off],p2=tiles_[0x8000+off];
            for(unsigned px=0;px<8;++px){
                const u8 bit=u8(0x80u>>px);
                decoded_tiles_[code*64+py*8+px]=u8(((p0&bit)?1:0)|((p1&bit)?2:0)|((p2&bit)?4:0));
            }
        }
    }
}

void FlickyVideo::markVideoRamDirty(unsigned offset){
    if(offset<0x1000){
        const unsigned page=offset>>11;
        const unsigned tile=(offset&0x7ff)>>1;
        if(page<2&&tile<1024)tile_dirty_[page*1024+tile]=1;
    }
    dirty_=true;
}

void FlickyVideo::rebuildDirtyTiles(const std::array<u8,0x1000>& vr){
    for(unsigned page=0;page<2;++page){
        const unsigned base=page*0x800;
        std::vector<u16>& pix=tile_page_pixels_[page];
        for(unsigned ti=0;ti<1024;++ti){
            const unsigned di=page*1024+ti;
            if(!tile_dirty_[di])continue;
            tile_dirty_[di]=0;
            const u16 td=u16(vr[base+ti*2])|(u16(vr[base+ti*2+1])<<8);
            const unsigned code=(((td>>4)&0x800)|(td&0x7ff))&0x7ff;
            const unsigned color=(td>>5)&0xff;
            const unsigned tx=(ti&31)*8,ty=(ti>>5)*8;
            const u8* src=&decoded_tiles_[code*64];
            for(unsigned py=0;py<8;++py){
                u16* dst=&pix[(ty+py)*256+tx];
                for(unsigned px=0;px<8;++px)dst[px]=u16(src[py*8+px]|(color<<3));
            }
        }
    }
}

void FlickyVideo::drawSpritesRange(const std::array<u8,0x800>& spr,int minY,int maxY,
                                    std::array<u8,1024>& coll,u8& summary){
    if (minY < 0) minY = 0;
    if (maxY >= NativeHeight) maxY = NativeHeight - 1;
    if (minY > maxY) return;
    for(int y=minY;y<=maxY;++y)
        std::fill(sprite_bitmap_.begin()+std::size_t(y)*NativeWidth,
                  sprite_bitmap_.begin()+std::size_t(y+1)*NativeWidth,0);
    if(sprites_.size()<0x8000)return;
    const bool flip=flipScreen();
    const unsigned gfxbanks=std::max<unsigned>(1,unsigned(sprites_.size()/0x8000));
    for(int sn=0;sn<32;++sn){
        const u8* s=&spr[sn*0x10];
        if(s[0]==0xff)return;
        u16 src=u16(s[6])|(u16(s[7])<<8);
        const u16 stride=u16(s[4])|(u16(s[5])<<8);
        unsigned bank=((s[3]&0x80)>>7)|((s[3]&0x40)>>5)|((s[3]&0x20)>>3);bank%=gfxbanks;
        const int xs=((s[2]|(int(s[3])<<8))&0x1ff);
        int bottom=int(s[1])+1,top=int(s[0])+1;
        if(flip){const int t=top;top=256-bottom;bottom=256-t;}
        const int first=std::max(top,minY),last=std::min(bottom-1,maxY);
        if(first>last)continue;
        src=u16(src+u16(u32(stride)*u32(first-top)));
        const u8* gfx=&sprites_[bank*0x8000];
        const u16 palettebase=u16(sn*0x10);
        for(int y=first;y<=last;++y){
            src=u16(src+stride);
            int delta=(src&0x8000)?-1:1;
            u16* row=&sprite_bitmap_[std::size_t(y)*NativeWidth];
            for(int x=xs,cur=src;;x+=4,cur+=delta){
                const u8 d=gfx[cur&0x7fff];
                const u8 c1=(cur&0x8000)?(d&15):(d>>4),c2=(cur&0x8000)?(d>>4):(d&15);
                if(c1==15)break;
                if(c1){
                    for(int i=0;i<2;++i){const int ex = flip ? (0x1fe - (x + i)) : (x + i);if(ex>=0&&ex<NativeWidth){u16& dst=row[ex];if((dst&15)!=0){coll[((dst>>4)&31)+32*sn]=1;summary=1;}dst=u16(c1|palettebase);}}
                }
                if(c2==15)break;
                if(c2){
                    for(int i=0;i<2;++i){const int ex = flip ? (0x1fe - (x + 2 + i)) : (x + 2 + i);if(ex>=0&&ex<NativeWidth){u16& dst=row[ex];if((dst&15)!=0){coll[((dst>>4)&31)+32*sn]=1;summary=1;}dst=u16(c2|palettebase);}}
                }
            }
        }
    }
}

void FlickyVideo::renderPartial(const std::array<u8,0x1000>& vr,const std::array<u8,0x800>& spr,
                                const std::array<u8,0x800>& pal,std::array<u8,64>& mix,
                                std::array<u8,1024>& sc,u8& msum,u8& ssum,int lastScanline){
    if (lastScanline < 0) return;
    if (lastScanline >= NativeHeight) lastScanline = NativeHeight - 1;
    const int first=next_scanline_;
    if(first>lastScanline)return;
    rebuildDirtyTiles(vr);

    if(video_mode_&0x10){
        const u32 c=rgbFromPaletteByte(pal[0]);
        std::fill(framebuffer_.begin()+std::size_t(first)*NativeWidth,
                  framebuffer_.begin()+std::size_t(lastScanline+1)*NativeWidth,c);
        next_scanline_=lastScanline+1;
        dirty_=next_scanline_<NativeHeight;
        return;
    }

    drawSpritesRange(spr,first,lastScanline,sc,ssum);
    int xscroll=int(s16(u16((u16(vr[0xffc])|(u16(vr[0xffd])<<8))+28)));
    int yscroll=vr[0xfbd];
    const bool flip=flipScreen();
    if(flip){xscroll=640-(xscroll&0x1ff);yscroll=764-(yscroll&0x1ff);}
    const std::vector<u16>& bgmap=tile_page_pixels_[0];
    const std::vector<u16>& fgmap=tile_page_pixels_[1];
    const bool haveLookup=lookup_.size()==0x100;

    for(int y=first;y<=lastScanline;++y){
        int bgy=(y+yscroll)&0x1ff;
        int fgy=y&0xff;
        int bgPageY=bgy&0xff;
        if(flip){fgy=255-fgy;bgPageY=255-bgPageY;}
        const u16* fgrow=&fgmap[std::size_t(fgy)*256];
        const u16* bgrow=&bgmap[std::size_t(bgPageY)*256];
        const u16* sprow=&sprite_bitmap_[std::size_t(y)*NativeWidth];
        u32* dst=&framebuffer_[std::size_t(y)*NativeWidth];
        for(int x=0;x<NativeWidth;++x){
            int fgx=(x/2)&0xff;
            int bgx=((x-xscroll)/2)&0x1ff; // C++ truncation toward zero matches the reference driver.
            int bgPageX=bgx&0xff;
            if(flip){fgx=255-fgx;bgPageX=255-bgPageX;}
            const u16 fg=fgrow[fgx],bg=bgrow[bgPageX],sp=sprow[x];
            const u8 li=u8((((sp&15)==0)?1:0)|((((fg&7)==0)?1:0)<<1)|(((fg>>9)&3)<<2)|((((bg&7)==0)?1:0)<<4)|(((bg>>9)&3)<<5));
            u8 lv=haveLookup?lookup_[li]:2;
            if(!(lv&4)){mix[((lv&8)<<2)|((sp>>4)&31)]=1;msum=1;}
            const unsigned sel=lv&3;
            const unsigned index=sel==0?(sp&0x1ff):(sel==1?(0x200|(fg&0x1ff)):(0x400|(bg&0x1ff)));
            dst[x]=rgbFromPaletteByte(pal[index&0x7ff]);
        }
    }
    next_scanline_=lastScanline+1;
    dirty_=next_scanline_<NativeHeight;
}

void FlickyVideo::render(const std::array<u8,0x1000>& vr,const std::array<u8,0x800>& spr,const std::array<u8,0x800>& pal,
                         std::array<u8,64>& mix,std::array<u8,1024>& sc,u8& msum,u8& ssum){
    renderPartial(vr,spr,pal,mix,sc,msum,ssum,NativeHeight-1);
}
} // namespace board_flicky
