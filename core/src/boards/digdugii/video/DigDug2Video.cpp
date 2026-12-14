// Created by Jacob Hodgkins

#include "DigDug2Video.h"
#include <algorithm>
namespace board_digdugii {
namespace {
// Exact normalized resistor-network weights for the Mappy-family palette:
// 1k/470/220 ohm for R/G and 470/220 ohm for B.
inline int weighted3(u8 bits){return (bits&1?33:0)+(bits&2?71:0)+(bits&4?151:0);}
inline int weighted2(u8 bits){return (bits&1?81:0)+(bits&2?174:0);}
inline u8 bitAt(const u8*data,int bit){return static_cast<u8>((data[bit>>3]>>(7-(bit&7)))&1);}
}

DigDug2Video::DigDug2Video():framebuffer_(NativeWidth*NativeHeight,0),romReady_(false){
    decodedTiles_.fill(0);decodedSprites_.fill(0);indirectRGB_.fill(0);
    tileIndirect_.fill(0);spriteIndirect_.fill(0);tileOpaqueMask_.fill(0);
    spriteOpaqueMask_.fill(0);hwPens_.fill(0);
    for(int col=0;col<36;++col)for(int row=0;row<60;++row)
        tileMap_[static_cast<std::size_t>(col)*60+row]=static_cast<u16>(tileMapIndex(col,row)&0x7ff);
}

void DigDug2Video::reset(){std::fill(framebuffer_.begin(),framebuffer_.end(),0);hwPens_.fill(0);}

void DigDug2Video::setROM(const DigDug2RomSet&r){
    // 8x8, 2bpp characters.  The source ROM region is already inverted by
    // the embedder, matching MAME's ROMREGION_INVERT declaration.
    for(int c=0;c<256;c++)for(int y=0;y<8;y++)for(int x=0;x<8;x++){
        static const int xo[8]={64,65,66,67,0,1,2,3};
        const int base=c*128+y*8+xo[x];
        // MAME gfx_element assigns the first plane offset to the most-significant
        // decoded pixel bit (planebit starts at 1 << (planes-1)).
        const u8 p=static_cast<u8>((bitAt(r.tiles.data(),base)<<1)|bitAt(r.tiles.data(),base+4));
        decodedTiles_[static_cast<std::size_t>(c)*64+y*8+x]=p;
    }

    // 16x16, 4bpp sprites from the two byte-interleaved sprite ROMs.
    for(int c=0;c<256;c++)for(int y=0;y<16;y++)for(int x=0;x<16;x++){
        const int xo=(x<4?x:(x<8?128+(x-4):(x<12?256+(x-8):384+(x-12))));
        const int yo=(y<8?y*16:512+(y-8)*16);
        const int base=c*1024+xo+yo;
        u8 p=0;
        for(int b=0;b<4;b++)
            p|=static_cast<u8>(bitAt(r.sprites.data(),base+b*4)<<(3-b));
        decodedSprites_[static_cast<std::size_t>(c)*256+y*16+x]=p;
    }

    for(int i=0;i<32;i++){
        const u8 p=r.paletteProm[i];
        const int rr=weighted3(p&7),gg=weighted3((p>>3)&7),bb=weighted2((p>>6)&3);
        indirectRGB_[i]=static_cast<u32>((rr<<16)|(gg<<8)|bb);
    }

    // Mappy-family palette mapping: character lookup selects indirect 16-31;
    // sprite lookup selects indirect 0-15.
    for(int i=0;i<256;i++)tileIndirect_[i]=static_cast<u8>((r.charLookupProm[i]&0xf)+0x10);
    for(int i=0;i<256;i++)spriteIndirect_[i]=static_cast<u8>(r.spriteLookupProm[i]&0xf);

    // Precompute exactly the same group transparency decisions used by the
    // reference tilemap/sprite transmask paths.  This also removes two PROM
    // comparisons from the hot pixel loops.
    for(int color=0;color<64;++color){
        u8 mask=0;
        for(int pen=0;pen<4;++pen)if(tileIndirect_[(color<<2)|pen]!=31)mask|=static_cast<u8>(1u<<pen);
        tileOpaqueMask_[color]=mask;
    }
    for(int color=0;color<16;++color){
        u16 mask=0;
        for(int pen=0;pen<16;++pen)if(spriteIndirect_[(color<<4)|pen]!=15)mask|=static_cast<u16>(1u<<pen);
        spriteOpaqueMask_[color]=mask;
    }
    romReady_=true;
}


u64 DigDug2Video::tileDecodeFingerprint() const {
    u64 h=1469598103934665603ULL;
    for(u8 v:decodedTiles_){h^=v;h*=1099511628211ULL;}
    return h;
}

u64 DigDug2Video::spriteDecodeFingerprint() const {
    u64 h=1469598103934665603ULL;
    for(u8 v:decodedSprites_){h^=v;h*=1099511628211ULL;}
    return h;
}

int DigDug2Video::tileMapIndex(int col,int row)const{
    col-=2;
    if(col&0x20){
        if(row&0x20)return 0x7ff;
        return ((row+2)&0xf)+(row&0x10)+((col&3)<<5)+0x780;
    }
    return col+(row<<5);
}

void DigDug2Video::drawTileLayer(const std::array<u8,0x1000>&v,u8 scroll,bool highOnly,bool transparent31,bool flip){
    for(int sy=0;sy<224;++sy){
        u8*dst=&hwPens_[static_cast<std::size_t>(sy)*288];
        for(int sx=0;sx<288;++sx){
            int tx=sx,ty=sy;
            if(flip){tx=287-tx;ty=223-ty;}
            const int col=tx>>3;
            int yy=ty;
            if(col>=2&&col<34){yy+=scroll;if(yy>=480)yy-=480;}
            const int row=yy>>3;
            const int idx=tileMap_[static_cast<std::size_t>(col)*60+row];
            const u8 attr=v[idx+0x800];
            if(highOnly&&!(attr&0x40))continue;
            const u8 pen=tilePixel(v[idx],tx&7,yy&7);
            const u8 color=attr&0x3f;
            if(transparent31&&!(tileOpaqueMask_[color]&static_cast<u8>(1u<<pen)))continue;
            dst[sx]=tileIndirect_[(color<<2)|pen];
        }
    }
}

void DigDug2Video::drawSprites(const std::array<u8,0x1800>&w,bool flip){
    const u8*spr=w.data()+0x780;
    const u8*s2=spr+0x800;
    const u8*s3=s2+0x800;
    static const u8 offsTbl[2][2]={{0,1},{2,3}};
    for(int offs=0;offs<0x80;offs+=2){
        if(((~s3[offs+1])&0x02)==0)continue;
        int sprite=spr[offs];
        // Hardware stores six color bits, but this gfx decode has 16 color
        // groups; the reference gfx element therefore wraps to the low nibble.
        const int color=spr[offs+1]&0x0f;
        int sx=s2[offs+1]+0x100*(s3[offs+1]&1)-40;
        int sy=256-s2[offs]+1; // one-scanline sprite buffering delay
        int fx=s3[offs]&1,fy=(s3[offs]>>1)&1;
        const int sizex=(s3[offs]&4)>>2,sizey=(s3[offs]&8)>>3;
        sprite&=~sizex;
        sprite&=~(sizey<<1);
        sy-=16*sizey;
        sy=(sy&0xff)-32;
        if(flip){fx^=1;fy^=1;}

        const u16 opaque=spriteOpaqueMask_[color];
        for(int by=0;by<=sizey;++by)for(int bx=0;bx<=sizex;++bx){
            const u8 code=static_cast<u8>(sprite+offsTbl[by^(sizey*fy)][bx^(sizex*fx)]);
            for(int y=0;y<16;++y){
                const int dy=sy+16*by+y;
                if(dy<0||dy>=224)continue;
                u8*dst=&hwPens_[static_cast<std::size_t>(dy)*288];
                const int srcy=fy?15-y:y;
                for(int x=0;x<16;++x){
                    const int dx=sx+16*bx+x;
                    if(dx<0||dx>=288)continue;
                    const int srcx=fx?15-x:x;
                    const u8 pen=spritePixel(code,srcx,srcy);
                    if(!(opaque&static_cast<u16>(1u<<pen)))continue;
                    dst[dx]=spriteIndirect_[(color<<4)|pen];
                }
            }
        }
    }
}

void DigDug2Video::render(const std::array<u8,0x1000>&v,const std::array<u8,0x1800>&w,u8 scroll,bool flip){
    if(!romReady_)return;
    // Exact Mappy-family priority order: opaque tilemap, sprites, then category-1
    // tiles redrawn with indirect color 31 transparent.
    drawTileLayer(v,scroll,false,false,flip);
    drawSprites(w,flip);
    drawTileLayer(v,scroll,true,true,flip);

    // Dig Dug II is ROT90.  Rotate the 288x224 hardware raster clockwise into
    // the frontend's 224x288 native portrait buffer.
    for(int y=0;y<224;++y){
        const u8*src=&hwPens_[static_cast<std::size_t>(y)*288];
        const int dx=223-y;
        for(int x=0;x<288;++x)framebuffer_[static_cast<std::size_t>(x)*NativeWidth+dx]=indirectRGB_[src[x]&31];
    }
}
}
