#include "SaintDragonVideo.h"
#include <algorithm>
#include <cstring>
namespace board_saintdragon {

SaintDragonVideo::SaintDragonVideo():framebuffer_(NativeWidth*NativeHeight,0xff000000u){reset();}

void SaintDragonVideo::reset(){
    framebuffer_.assign(NativeWidth*NativeHeight,0xff000000u);
    palette_.fill(0);
    palette_rgb_.fill(0xff000000u);
    object_.fill(0);
    for(auto&v:scroll_)v.fill(0xffff);
    for(auto&r:scroll_regs_)r.fill(0);
    object_buf1_.fill(0);object_buf2_.fill(0);sprite_buf1_.fill(0);sprite_buf2_.fill(0);
    for(auto&line:sprite_trail_pen_)line.fill(0x7fff);
    for(auto& mode:prepared_sprites_)mode.clear();
    for(auto& mode:sprite_line_indices_)for(auto& line:mode)line.clear();
    active_layers_=sprite_flag_=screen_flag_=0;
}

void SaintDragonVideo::decodePacked8x8(const std::vector<u8>& packed,std::vector<u8>& decoded){
    const std::size_t tiles=packed.size()/32u;
    decoded.assign(tiles*64u,15);
    for(std::size_t t=0;t<tiles;++t){
        const std::size_t src=t*32u,dst=t*64u;
        for(int y=0;y<8;++y){
            const std::size_t row=src+static_cast<std::size_t>(y)*4u;
            const std::size_t out=dst+static_cast<std::size_t>(y)*8u;
            for(int x=0;x<4;++x){
                const u8 b=packed[row+static_cast<unsigned>(x)];
                decoded[out+static_cast<unsigned>(x*2)]=b>>4;
                decoded[out+static_cast<unsigned>(x*2+1)]=b&15;
            }
        }
    }
}

void SaintDragonVideo::setGraphics(const std::vector<u8>&a,const std::vector<u8>&b,const std::vector<u8>&c,
                                   const std::vector<u8>&s,const std::vector<u8>&p){
    decodePacked8x8(a,decoded_gfx_[0]);
    decodePacked8x8(b,decoded_gfx_[1]);
    decodePacked8x8(c,decoded_gfx_[2]);

    // Sprites use the Mega System 1 grouped 2x2 layout. Decode packed 8x8
    // elements first, then assemble each hardware 16x16 code TL/BL/TR/BR
    // (column-major), matching gfx_8x8x4_col_2x2_group_packed_msb.
    std::vector<u8> sprite8;
    decodePacked8x8(s,sprite8);
    const std::size_t codes=s.size()/128u;
    decoded_sprite_.assign(codes*256u,15);
    for(std::size_t code=0;code<codes;++code){
        u8* dst=&decoded_sprite_[code*256u];
        for(int y=0;y<16;++y){
            for(int x=0;x<16;++x){
                const int qx=x>>3,qy=y>>3;
                const std::size_t subtile=code*4u+static_cast<unsigned>(qx*2+qy);
                const std::size_t si=subtile*64u+static_cast<unsigned>(y&7)*8u+static_cast<unsigned>(x&7);
                dst[static_cast<unsigned>(y)*16u+static_cast<unsigned>(x)]=si<sprite8.size()?sprite8[si]:15;
            }
        }
    }
    prom_=p;
    rebuildPriorityTables();
    rebuildSpriteCache();
}

u32 SaintDragonVideo::decodePaletteWord(u16 w){
    // Exact MAME raw_to_rgb_converter::RRRRGGGGBBBBRGBx_decoder mapping:
    // the low RGB bits are raw bits 3/2/1 respectively.
    const unsigned r5=((static_cast<unsigned>(w)>>11)&0x1eu)|((static_cast<unsigned>(w)>>3)&1u);
    const unsigned g5=((static_cast<unsigned>(w)>>7)&0x1eu)|((static_cast<unsigned>(w)>>2)&1u);
    const unsigned b5=((static_cast<unsigned>(w)>>3)&0x1eu)|((static_cast<unsigned>(w)>>1)&1u);
    const unsigned r=(r5<<3)|(r5>>2);
    const unsigned g=(g5<<3)|(g5>>2);
    const unsigned b=(b5<<3)|(b5>>2);
    return 0xff000000u|(r<<16)|(g<<8)|b;
}

void SaintDragonVideo::rebuildPaletteEntry(std::size_t i){
    if(i<palette_.size())palette_rgb_[i]=decodePaletteWord(palette_[i]);
}

void SaintDragonVideo::paletteWrite(std::size_t i,u16 v,u16 m){
    if(i>=palette_.size())return;
    const u16 nv=combine(palette_[i],v,m);
    if(nv==palette_[i])return;
    palette_[i]=nv;
    rebuildPaletteEntry(i);
}
void SaintDragonVideo::objectWrite(std::size_t i,u16 v,u16 m){if(i<object_.size())object_[i]=combine(object_[i],v,m);}
u16 SaintDragonVideo::scrollRead(int l,std::size_t i)const{return l>=0&&l<3&&i<scroll_[l].size()?scroll_[l][i]:0xffff;}
void SaintDragonVideo::scrollWrite(int l,std::size_t i,u16 v,u16 m){if(l>=0&&l<3&&i<scroll_[l].size())scroll_[l][i]=combine(scroll_[l][i],v,m);}
u16 SaintDragonVideo::scrollRegRead(int l,int r)const{return l>=0&&l<3&&r>=0&&r<3?scroll_regs_[l][r]:0xffff;}
void SaintDragonVideo::scrollRegWrite(int l,int r,u16 v,u16 m){if(l>=0&&l<3&&r>=0&&r<3)scroll_regs_[l][r]=combine(scroll_regs_[l][r],v,m);}
void SaintDragonVideo::setActiveLayers(u16 v,u16 m){active_layers_=combine(active_layers_,v,m);}
void SaintDragonVideo::setSpriteFlag(u16 v,u16 m){sprite_flag_=combine(sprite_flag_,v,m);}
void SaintDragonVideo::setScreenFlag(u16 v,u16 m){screen_flag_=combine(screen_flag_,v,m);}

void SaintDragonVideo::rebuildPriorityTables(){
    priority_prom_valid_=prom_.size()>=0x200u;
    priority_bottom_.fill(0);
    for(auto& byEnable:priority_selector_)for(auto& lut:byEnable)lut.fill(0xff);
    if(!priority_prom_valid_)return;

    for(unsigned pri=0;pri<16;++pri){
        const u8 bottom=prom_[pri<<5]&3u;
        priority_bottom_[pri]=bottom;
        for(unsigned rawEnable=0;rawEnable<8;++rawEnable){
            unsigned enabled=rawEnable;
            if(bottom<3)enabled|=1u<<bottom; // priority chain's bottom tile layer cannot be disabled
            auto& lut=priority_selector_[pri][rawEnable];
            for(unsigned state=0;state<32;++state){
                const u8 top=prom_[(pri<<5)|state]&3u;
                u8 selected=0xff;
                if(top==3){
                    if(state&0x10u)selected=3;
                }else if((enabled&(1u<<top)) && ((state&(2u<<top)) || top==bottom)){
                    selected=top;
                }
                lut[state]=selected;
            }
        }
    }
}

void SaintDragonVideo::renderLayerLine(int l,int bs,std::array<u16,NativeWidth>&packed)const{
    if(l<0||l>2||decoded_gfx_[l].empty()){
        packed.fill(static_cast<u16>((l<0?0:l)*0x100+15));
        return;
    }

    const u16 f=scroll_regs_[l][2];
    const bool mode8=(f&0x10)!=0;
    const int shape=f&3;
    static const int px8[4]={8,4,4,2},py8[4]={1,2,2,4};
    static const int px16[4]={16,8,4,2},py16[4]={2,4,8,16};
    const int pagesX=mode8?px8[shape]:px16[shape];
    const int pagesY=mode8?py8[shape]:py16[shape];
    const int mapW=pagesX*256,mapH=pagesY*256;
    const unsigned mapMaskX=static_cast<unsigned>(mapW-1);
    const unsigned mapMaskY=static_cast<unsigned>(mapH-1);
    const bool flip=(screen_flag_&1)!=0;
    const int screenY=flip?255-bs:bs;
    const int sy=static_cast<int>(static_cast<unsigned>(screenY+static_cast<int>(scroll_regs_[l][1]))&mapMaskY);
    int sx=static_cast<int>(static_cast<unsigned>((flip?255:0)+static_cast<int>(scroll_regs_[l][0]))&mapMaskX);
    const int xstep=flip?-1:1;
    const std::vector<u8>& gfx=decoded_gfx_[l];

    // Tile/page geometry is power-of-two and the source coordinate advances
    // monotonically. Process one 8-pixel source-tile run at a time so tilemap
    // address/color calculations happen ~32 times per line instead of 256.
    int outX=0;
    if(mode8){
        const int row=sy>>3;
        const u32 rowBase=static_cast<u32>((row/32)*1024*pagesX+(row%32));
        const unsigned py=static_cast<unsigned>(sy&7);
        while(outX<NativeWidth){
            const int local=sx&7;
            int run=xstep>0?(8-local):(local+1);
            run=std::min(run,NativeWidth-outX);
            const u32 wi=static_cast<u32>((sx>>3)*32)+rowBase;
            const u16 code=scroll_[l][wi];
            const u32 tile=code&0x0fff;
            const u16 penBase=static_cast<u16>(l*0x100+((code>>12)&15)*16);
            const std::size_t srcBase=static_cast<std::size_t>(tile)*64u+py*8u;
            const bool valid=srcBase+7u<gfx.size();
            int srcx=local;
            for(int i=0;i<run;++i,srcx+=xstep){
                const u8 p=valid?gfx[srcBase+static_cast<unsigned>(srcx)]:15;
                packed[outX+i]=static_cast<u16>(penBase+p+(p!=15?0x8000u:0u));
            }
            outX+=run;
            sx=static_cast<int>(static_cast<unsigned>(sx+xstep*run)&mapMaskX);
        }
    }else{
        const int row16=sy>>4;
        const u32 rowBase=static_cast<u32>((row16/16)*256*pagesX+(row16%16));
        const unsigned subY=static_cast<unsigned>((sy>>3)&1);
        const unsigned py=static_cast<unsigned>(sy&7);
        while(outX<NativeWidth){
            const int local=sx&7;
            int run=xstep>0?(8-local):(local+1);
            run=std::min(run,NativeWidth-outX);
            const u32 wi=static_cast<u32>((sx>>4)*16)+rowBase;
            const u16 code=scroll_[l][wi];
            const u32 sub=static_cast<u32>(((sx>>3)&1)*2)+subY;
            const u32 tile=(code&0x0fff)*4u+sub;
            const u16 penBase=static_cast<u16>(l*0x100+((code>>12)&15)*16);
            const std::size_t srcBase=static_cast<std::size_t>(tile)*64u+py*8u;
            const bool valid=srcBase+7u<gfx.size();
            int srcx=local;
            for(int i=0;i<run;++i,srcx+=xstep){
                const u8 p=valid?gfx[srcBase+static_cast<unsigned>(srcx)]:15;
                packed[outX+i]=static_cast<u16>(penBase+p+(p!=15?0x8000u:0u));
            }
            outX+=run;
            sx=static_cast<int>(static_cast<unsigned>(sx+xstep*run)&mapMaskX);
        }
    }
}

void SaintDragonVideo::rebuildSpriteCache(){
    for(int flip=0;flip<2;++flip){
        prepared_sprites_[flip].clear();
        prepared_sprites_[flip].reserve(1024);
        for(auto& line:sprite_line_indices_[flip])line.clear();
    }

    const u16*obj=object_buf2_.data();
    const u16*spr=sprite_buf2_.data();
    // Keep precisely the original draw traversal order. Each accepted object
    // is binned into the visible scanlines it can touch; later rendering then
    // examines only those objects, while first-drawn-wins priority is unchanged.
    for(int offs=(0x800-8)/2;offs>=0;offs-=4){
        for(int bank=0;bank<4;++bank){
            const u16*o=&obj[offs+(0x800/2)*bank];
            const u16*sd=&spr[(o[0]&0x7f)*8];
            const u16 attr=sd[4];
            if(((attr&0xc0)>>6)!=bank)continue;
            const int baseSx=sign9(sd[5]+o[1]);
            const int baseSy=sign9(sd[6]+o[2]);
            const u16 code=static_cast<u16>((sd[7]+o[3])&0x0fff);
            const bool baseFx=(attr&0x40)!=0,baseFy=(attr&0x80)!=0;
            for(int flip=0;flip<2;++flip){
                PreparedSprite d;
                d.sx=flip?240-baseSx:baseSx;
                d.sy=flip?240-baseSy:baseSy;
                d.code=code;d.attr=attr;
                d.flipx=flip?!baseFx:baseFx;
                d.flipy=flip?!baseFy:baseFy;
                const std::size_t idx=prepared_sprites_[flip].size();
                prepared_sprites_[flip].push_back(d);
                const int first=std::max(16,d.sy);
                const int last=std::min(239,d.sy+15);
                if(first<=last){
                    for(int line=first;line<=last;++line)
                        sprite_line_indices_[flip][line-16].push_back(static_cast<u16>(idx));
                }
            }
        }
    }
}

void SaintDragonVideo::buildSpriteLine(int y,std::array<u16,NativeWidth>&pix){
    const int visibleY=y-16;
    if(visibleY<0||visibleY>=NativeHeight){pix.fill(0x7fff);return;}
    const bool trails=(sprite_flag_&0x10)!=0;
    const u8 trailParam=static_cast<u8>(sprite_flag_&0x0f);
    if(trails){
        pix=sprite_trail_pen_[visibleY];
        if(trailParam){
            for(int x=0;x<NativeWidth;++x){
                const u16 old=pix[x];
                if(old!=0x7fff){
                    const unsigned local=static_cast<unsigned>((old&0x03ffu)-0x300u)&0xffu;
                    if(((local&0xf0u)>>4)<trailParam)pix[x]=0x7fff;
                }
            }
        }
    }else pix.fill(0x7fff);

    const int flip=(screen_flag_&1)?1:0;
    const auto& descriptors=prepared_sprites_[flip];
    const auto& lineList=sprite_line_indices_[flip][visibleY];
    const u32 colorMask=(sprite_flag_&0x100)?7u:15u;
    for(u16 index:lineList){
        if(index>=descriptors.size())continue;
        const PreparedSprite& d=descriptors[index];
        int srcY=y-d.sy;
        if(d.flipy)srcY=15-srcY;
        const u8 mosaic=static_cast<u8>((d.attr>>8)&0x0f);
        const bool mosaicSol=(d.attr&0x1000)!=0;
        srcY=mosaicSol?(srcY|mosaic):(srcY&~mosaic);
        const std::size_t rowOff=static_cast<std::size_t>(d.code)*256u+static_cast<unsigned>(srcY)*16u;
        if(rowOff+15u>=decoded_sprite_.size())continue;
        const u8* src=&decoded_sprite_[rowOff];
        const u32 color=d.attr&colorMask;
        const u16 pri=(d.attr&8)?0x4000u:0u;
        for(int dx=0;dx<16;++dx){
            const int xx=d.sx+dx;
            if(xx<0||xx>=NativeWidth||(pix[xx]&0x8000u))continue;
            int srcX=d.flipx?15-dx:dx;
            srcX=mosaicSol?(srcX|mosaic):(srcX&~mosaic);
            const u8 p=src[srcX];
            if(p==15)continue;
            pix[xx]=static_cast<u16>(0x8000u|pri|(0x0300u+color*16u+p));
        }
    }

    // Persist the visual trail/priority bits but not the current-pass marker,
    // so an older trail pixel never blocks a new sprite on the next frame.
    auto& trail=sprite_trail_pen_[visibleY];
    for(int x=0;x<NativeWidth;++x){
        const u16 v=pix[x];
        if(v==0x7fff)trail[x]=0x7fff;
        else trail[x]=static_cast<u16>(v&0x7fffu);
    }
}

void SaintDragonVideo::renderScanline(int bs){
    if(bs<16||bs>239)return;
    const int y=bs-16;
    const unsigned priCode=(active_layers_>>8)&15u;
    const unsigned rawEnable=active_layers_&7u;
    const int bottom=priority_prom_valid_?priority_bottom_[priCode]:0;
    bool en[3]={(rawEnable&1u)!=0,(rawEnable&2u)!=0,(rawEnable&4u)!=0};
    if(bottom<3)en[bottom]=true;

    std::array<std::array<u16,NativeWidth>,3> lp;
    for(int l=0;l<3;++l)if(en[l])renderLayerLine(l,bs,lp[l]);

    std::array<u16,NativeWidth> sp;
    const bool spritesEnabled=(active_layers_&8)!=0;
    if(spritesEnabled)buildSpriteLine(bs,sp);

    const bool split=(sprite_flag_&0x100)!=0;
    u32*dst=&framebuffer_[static_cast<std::size_t>(y)*NativeWidth];
    if(priority_prom_valid_){
        const auto& select=priority_selector_[priCode][rawEnable];
        for(int x=0;x<NativeWidth;++x){
            unsigned state=0;
            if(en[0]&&(lp[0][x]&0x8000u))state|=0x02u;
            if(en[1]&&(lp[1][x]&0x8000u))state|=0x04u;
            if(en[2]&&(lp[2][x]&0x8000u))state|=0x08u;
            const bool s=spritesEnabled&&((sp[x]&0x7fffu)!=0x7fffu);
            if(s){state|=0x10u;if(split&&(sp[x]&0x4000u)==0)state|=0x01u;}
            const u8 source=select[state];
            u16 pen=0;
            if(source==3)pen=spritesEnabled?static_cast<u16>(sp[x]&0x03ffu):0;
            else if(source<3)pen=static_cast<u16>(lp[source][x]&0x03ffu);
            dst[x]=paletteColor(pen);
        }
    }else{
        // Defensive fallback for malformed/non-Saint-Dragon data. The shipped
        // ROM validator requires the real 0x200-byte priority PROM.
        for(int x=0;x<NativeWidth;++x){
            const bool s=spritesEnabled&&((sp[x]&0x7fffu)!=0x7fffu);
            if(s)dst[x]=paletteColor(static_cast<u16>(sp[x]&0x03ffu));
            else if(en[2]&&(lp[2][x]&0x8000u))dst[x]=paletteColor(static_cast<u16>(lp[2][x]&0x03ffu));
            else if(en[1]&&(lp[1][x]&0x8000u))dst[x]=paletteColor(static_cast<u16>(lp[1][x]&0x03ffu));
            else if(en[0])dst[x]=paletteColor(static_cast<u16>(lp[0][x]&0x03ffu));
            else dst[x]=paletteColor(0);
        }
    }
}

void SaintDragonVideo::vblankBuffer(const u8*w,std::size_t n){
    object_buf2_=object_buf1_;
    object_buf1_=object_;
    sprite_buf2_=sprite_buf1_;
    if(n>=0xa000){
        for(std::size_t i=0;i<sprite_buf1_.size();++i){
            const std::size_t a=0x8000+i*2;
            sprite_buf1_[i]=static_cast<u16>((w[a]<<8)|w[a+1]);
        }
    }
    rebuildSpriteCache();
}
}
