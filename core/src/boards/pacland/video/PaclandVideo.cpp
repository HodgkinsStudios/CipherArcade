#include "PaclandVideo.h"
#include <algorithm>

namespace board_pacland {

PaclandVideo::PaclandVideo() : framebuffer_(NativeWidth*NativeHeight,0xff000000u),
    sprite_normal_(NativeWidth*NativeHeight,-1), sprite_top_(NativeWidth*NativeHeight,-1),
    sprite_high_(NativeWidth*NativeHeight,0), palette_bank_(0), flip_(false) {
    scroll_[0]=scroll_[1]=0;
    for (std::size_t b=0;b<4;++b) for (std::size_t i=0;i<256;++i) rgb_banks_[b][i]=0xff000000u;
    fg_lut_.fill(0xff); bg_lut_.fill(0xff); sprite_lut_.fill(0xff);
}

void PaclandVideo::reset() {
    scroll_[0]=scroll_[1]=0; palette_bank_=0; flip_=false;
    std::fill(framebuffer_.begin(),framebuffer_.end(),0xff000000u);
}

void PaclandVideo::setROMs(const std::vector<u8>& fg, const std::vector<u8>& bg,
                           const std::vector<u8>& sprites, const std::vector<u8>& proms) {
    fg_rom_=fg; bg_rom_=bg; sprite_rom_=sprites; proms_=proms;
    decodeGraphics(); rebuildPalette();
}

void PaclandVideo::decodeGraphics() {
    fg_dec_.assign(512*64,0); bg_dec_.assign(512*64,0); sprite_dec_.assign(512*256,0);

    // Decode using the board's literal bit offsets.  Namco graphics offsets
    // are expressed MSB-first within each byte, matching the hardware/MAME
    // and FBNeo layouts.
    const int charPlane[2] = { 0, 4 };
    const int charX[8] = { 64,65,66,67, 0,1,2,3 };
    const int charY[8] = { 0,8,16,24,32,40,48,56 };
    const std::vector<u8>* srcs[2] = { &fg_rom_, &bg_rom_ };
    std::vector<u8>* dsts[2] = { &fg_dec_, &bg_dec_ };
    for (int which=0; which<2; ++which) {
        const std::vector<u8>& src=*srcs[which]; std::vector<u8>& dst=*dsts[which];
        if (src.size()<0x2000) continue;
        for (int code=0; code<512; ++code) for (int y=0;y<8;++y) for(int x=0;x<8;++x) {
            u8 px=0;
            for (int pl=0;pl<2;++pl) {
                const unsigned bit=(unsigned)(code*128 + charPlane[pl] + charY[y] + charX[x]);
                // MAME gfx_layout plane 0 is the most-significant pixel bit.
                // Pac-Land's 2bpp character planes therefore contribute bits
                // 1,0 respectively (not 0,1).
                px |= (u8)(((src[bit>>3] >> (7-(bit&7))) & 1) << (1-pl));
            }
            dst[(std::size_t)code*64+y*8+x]=px;
        }
    }

    if (sprite_rom_.size()>=0x10000) {
        const int spritePlane[4] = { 0,4, 0x8000*8+0, 0x8000*8+4 };
        const int spriteX[16] = { 0,1,2,3,64,65,66,67,128,129,130,131,192,193,194,195 };
        const int spriteY[16] = { 0,8,16,24,32,40,48,56, 256,264,272,280,288,296,304,312 };
        for (int code=0;code<512;++code) for(int y=0;y<16;++y) for(int x=0;x<16;++x) {
            u8 px=0;
            for(int pl=0;pl<4;++pl) {
                const unsigned bit=(unsigned)(code*512 + spritePlane[pl] + spriteY[y] + spriteX[x]);
                // As above, gfx_layout plane 0 is the MSB.  The four sprite
                // planes contribute pixel bits 3,2,1,0 in listed order.
                px |= (u8)(((sprite_rom_[bit>>3] >> (7-(bit&7))) & 1) << (3-pl));
            }
            sprite_dec_[(std::size_t)code*256+y*16+x]=px;
        }
    }
}

void PaclandVideo::rebuildPalette() {
    if(proms_.size()<0x1400) return;
    for(unsigned bank=0;bank<4;++bank) for(unsigned i=0;i<256;++i) {
        const u8 rg=proms_[bank*256+i];
        const u8 bp=proms_[0x400+bank*256+i];
        auto cv=[](int b0,int b1,int b2,int b3)->u8 { return (u8)(0x0e*b0+0x1f*b1+0x43*b2+0x8f*b3); };
        const u8 r=cv((rg>>0)&1,(rg>>1)&1,(rg>>2)&1,(rg>>3)&1);
        const u8 g=cv((rg>>4)&1,(rg>>5)&1,(rg>>6)&1,(rg>>7)&1);
        const u8 bl=cv((bp>>0)&1,(bp>>1)&1,(bp>>2)&1,(bp>>3)&1);
        rgb_banks_[bank][i]=0xff000000u|((u32)r<<16)|((u32)g<<8)|bl;
    }
    for(unsigned i=0;i<0x400;++i) {
        fg_lut_[i]=proms_[0x800+i];
        bg_lut_[i]=proms_[0xc00+i];
        sprite_lut_[i]=proms_[0x1000+i];
    }
}

u8 PaclandVideo::charPixel(bool fg,unsigned code,int x,int y) const {
    const std::vector<u8>& d=fg?fg_dec_:bg_dec_;
    code&=0x1ff; return d.empty()?0:d[code*64+(y&7)*8+(x&7)];
}
u8 PaclandVideo::spritePixel(unsigned code,int x,int y) const {
    code&=0x1ff; return sprite_dec_.empty()?0:sprite_dec_[code*256+(y&15)*16+(x&15)];
}
u8 PaclandVideo::tileLookup(bool fg,unsigned color,u8 pen) const { return (fg?fg_lut_:bg_lut_)[((color&0xff)<<2)|(pen&3)]; }
u8 PaclandVideo::spriteLookup(unsigned color,u8 pen) const { return sprite_lut_[((color&0x3f)<<4)|(pen&15)]; }
u32 PaclandVideo::rgbFor(u8 i) const { return rgb_banks_[palette_bank_][i]; }

bool PaclandVideo::tileAt(bool isFg,int screenX,int screenY,const std::array<u8,0x1000>& ram,
                          u8& indirect,bool& priority) const {
    // Native output coordinates are the 288x224 visible field.  These offsets
    // are the same board-relative offsets used by the established Pac-Land
    // implementations: BG scroll has +21, FG scrolling rows +24, and the top
    // and bottom FG status strips remain unscrolled.
    int worldY;
    int worldX;
    if(!flip_) {
        worldY=(screenY+16)&0xff;
        if(isFg){
            const int scrollx=(scroll_[0]+24)&0x1ff;
            worldX=(screenX+((worldY>=40&&worldY<232)?scrollx:24))&0x1ff;
        }else{
            worldX=(screenX+((scroll_[1]+21)&0x1ff))&0x1ff;
        }
    } else {
        // Invert the exact tile positions used by the CUS36/CUS13 path.
        // FBNeo/MAME-equivalent flipped origins are 457 for FG and 454 for BG;
        // adding the seven-pixel local mirror gives 464/461 here.
        worldY=(239-screenY)&0xff;
        if(isFg){
            const int scrollx=(scroll_[0]+24-7)&0x1ff;
            const int rowBase=worldY&~7;
            const int offs=(rowBase>=40&&rowBase<232)?scrollx:24;
            worldX=(464-screenX+offs)&0x1ff;
        }else{
            worldX=(461-screenX+((scroll_[1]+21)&0x1ff))&0x1ff;
        }
    }
    int col=(worldX>>3)&63, row=(worldY>>3)&31;
    const unsigned offs=(unsigned)((row*64+col)*2);
    const u8 lo=ram[offs&0xfff], attr=ram[(offs+1)&0xfff];
    const unsigned code=(unsigned)lo|((unsigned)(attr&1)<<8);
    unsigned color;
    if(isFg) color=((code&0x1e0)>>1)|((attr&0x1e)>>1);
    else color=((code&0x1c0)>>1)|((attr&0x3e)>>1);
    int x=worldX&7, y=worldY&7;
    if(attr&0x40)x=7-x;
    if(attr&0x80)y=7-y;
    const u8 pen=charPixel(isFg,code,x,y);
    indirect=tileLookup(isFg,color,pen);
    priority=isFg && ((attr&0x20)!=0);
    return !isFg || ((indirect&0x7f)!=0x7f);
}

void PaclandVideo::render(const std::array<u8,0x1000>& fgRam,
                          const std::array<u8,0x1000>& bgRam,
                          const std::array<u8,0x1800>& spr) {
    std::fill(sprite_normal_.begin(),sprite_normal_.end(),(s16)-1);
    std::fill(sprite_top_.begin(),sprite_top_.end(),(s16)-1);
    std::fill(sprite_high_.begin(),sprite_high_.end(),(u8)0);

    // Sprite generator: same 04XX/11XX/12XX family arrangement as Mappy.
    const unsigned bases[3]={0x780,0xf80,0x1780};
    const u8* r0=&spr[bases[0]], *r1=&spr[bases[1]], *r2=&spr[bases[2]];
    for(unsigned offs=0;offs<0x80;offs+=2) {
        unsigned code=r0[offs]|((unsigned)(r2[offs]&0x80)<<1);
        const unsigned color=r0[offs+1]&0x3f;
        int sx=(int)r1[offs+1]+256*(r2[offs+1]&1)-47;
        int sy=256-(int)r1[offs]+9;
        int flipx=r2[offs]&1, flipy=(r2[offs]>>1)&1;
        const int sizex=(r2[offs]>>2)&1, sizey=(r2[offs]>>3)&1;
        code&=~(unsigned)sizex; code&=~((unsigned)sizey<<1);
        if(flip_) { flipx^=1; flipy^=1; }
        sy=((sy-16*sizey)&0xff)-32;
        sx-=24; sy-=16;
        static const int go[2][2]={{0,1},{2,3}};
        for(int cy=0;cy<=sizey;++cy) for(int cx=0;cx<=sizex;++cx) {
            const unsigned scode=(code+(unsigned)go[cy^(sizey*flipy)][cx^(sizex*flipx)])&0x1ff;
            const u8* src=&sprite_dec_[(std::size_t)scode*256];
            for(int yy=0;yy<16;++yy) {
                const int py=sy+cy*16+yy;
                if(py<0||py>=NativeHeight) continue;
                const int gy=flipy?15-yy:yy;
                const u8* row=src+gy*16;
                for(int xx=0;xx<16;++xx) {
                    const int px=sx+cx*16+xx;
                    if(px<0||px>=NativeWidth) continue;
                    const int gx=flipx?15-xx:xx;
                    const u8 pen=row[gx];
                    const unsigned palettePen=((color&0x3f)<<4)|(pen&0x0f);
                    const u8 ind=sprite_lut_[palettePen];
                    const std::size_t di=(std::size_t)py*NativeWidth+px;
                    if(ind<0x80) sprite_high_[di]=1; // CUS29 external cookie-cut priority OR RAM.
                    // Keep the palette pen, not merely its indirect RGB index.
                    if((ind&0x7f)!=0x7f) sprite_normal_[di]=(s16)palettePen;
                    if(ind>=0xf0 && ind!=0xff) sprite_top_[di]=(s16)palettePen;
                }
            }
        }
    }

    // Render both tilemaps scanline-by-scanline.  Tile RAM, code, color and
    // decoded row pointers are fetched once per 8-pixel tile run instead of
    // being reconstructed for every pixel.  The world-coordinate equations
    // are exactly the same as tileAt(), including Pac-Land's asymmetric
    // flipped-screen origins.
    for(int y=0;y<NativeHeight;++y) {
        int worldY, fgBase, bgBase;
        if(!flip_) {
            worldY=(y+16)&0xff;
            fgBase=((worldY>=40&&worldY<232)?((scroll_[0]+24)&0x1ff):24);
            bgBase=(scroll_[1]+21)&0x1ff;
        } else {
            worldY=(239-y)&0xff;
            const int rowBase=worldY&~7;
            fgBase=((rowBase>=40&&rowBase<232)?((scroll_[0]+24-7)&0x1ff):24);
            bgBase=(scroll_[1]+21)&0x1ff;
        }

        const int tileRow=(worldY>>3)&31;
        const int rawY=worldY&7;
        int lastFgCol=-1,lastBgCol=-1;
        unsigned fgCode=0,bgCode=0,fgColor=0,bgColor=0;
        u8 fgAttr=0,bgAttr=0;
        const u8* fgRow=0; const u8* bgRow=0;
        bool fgPri=false;

        for(int x=0;x<NativeWidth;++x) {
            const int fwx=!flip_ ? ((x+fgBase)&0x1ff) : ((464-x+fgBase)&0x1ff);
            const int bwx=!flip_ ? ((x+bgBase)&0x1ff) : ((461-x+bgBase)&0x1ff);
            const int fcol=(fwx>>3)&63, bcol=(bwx>>3)&63;

            if(fcol!=lastFgCol) {
                lastFgCol=fcol;
                const unsigned off=(unsigned)((tileRow*64+fcol)*2);
                const u8 lo=fgRam[off&0xfff]; fgAttr=fgRam[(off+1)&0xfff];
                fgCode=(unsigned)lo|((unsigned)(fgAttr&1)<<8);
                fgColor=((fgCode&0x1e0)>>1)|((fgAttr&0x1e)>>1);
                int gy=rawY; if(fgAttr&0x80)gy=7-gy;
                fgRow=&fg_dec_[(std::size_t)(fgCode&0x1ff)*64+(gy&7)*8];
                fgPri=(fgAttr&0x20)!=0;
            }
            if(bcol!=lastBgCol) {
                lastBgCol=bcol;
                const unsigned off=(unsigned)((tileRow*64+bcol)*2);
                const u8 lo=bgRam[off&0xfff]; bgAttr=bgRam[(off+1)&0xfff];
                bgCode=(unsigned)lo|((unsigned)(bgAttr&1)<<8);
                bgColor=((bgCode&0x1c0)>>1)|((bgAttr&0x3e)>>1);
                int gy=rawY; if(bgAttr&0x80)gy=7-gy;
                bgRow=&bg_dec_[(std::size_t)(bgCode&0x1ff)*64+(gy&7)*8];
            }

            int fx=fwx&7,bx=bwx&7;
            if(fgAttr&0x40)fx=7-fx;
            if(bgAttr&0x40)bx=7-bx;
            const u8 fg=fg_lut_[((fgColor&0xff)<<2)|(fgRow[fx]&3)];
            const u8 bg=bg_lut_[((bgColor&0xff)<<2)|(bgRow[bx]&3)];
            const bool fgOpaque=(fg&0x7f)!=0x7f;
            const std::size_t di=(std::size_t)y*NativeWidth+x;

            u32 c=rgbFor(bg);
            if(fgOpaque && !fgPri && !sprite_high_[di])c=rgbFor(fg);
            if(sprite_normal_[di]>=0)c=rgbFor(sprite_lut_[(unsigned)sprite_normal_[di]]);
            if(fgOpaque && fgPri && !sprite_high_[di])c=rgbFor(fg);
            // The CUS29 top pass compares the actual sprite palette pen before
            // the indirect lookup PROM, preserving sprite/sprite priority when
            // distinct pens alias to the same output color.
            if(sprite_top_[di]>=0 && sprite_normal_[di]==sprite_top_[di])
                c=rgbFor(sprite_lut_[(unsigned)sprite_top_[di]]);
            framebuffer_[di]=c;
        }
    }
}

} // namespace board_pacland
