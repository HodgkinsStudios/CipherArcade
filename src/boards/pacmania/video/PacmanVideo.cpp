#include "PacmanVideo.h"
#include <algorithm>

namespace board_pacmania {

PacmanVideo::PacmanVideo()
    : chars_(0),mask_(0),sprites_(0),raw_(RawWidth*RawHeight,0xff000000u),
      framebuffer_(NativeWidth*NativeHeight,0xff000000u),
      pen_buffer_(RawWidth*RawHeight,0xffff),priority_(RawWidth*RawHeight,0) {}

void PacmanVideo::reset(){
    std::fill(raw_.begin(),raw_.end(),0xff000000u);
    std::fill(framebuffer_.begin(),framebuffer_.end(),0xff000000u);
    std::fill(pen_buffer_.begin(),pen_buffer_.end(),0xffff);
    std::fill(priority_.begin(),priority_.end(),0);
}
void PacmanVideo::setROMs(const std::vector<u8>& c,const std::vector<u8>& m,const std::vector<u8>& s){chars_=&c;mask_=&m;sprites_=&s;}

u8 PacmanVideo::tilePixel(u16 code,int x,int y) const {
    if (!chars_) return 0;
    code &= 0x3fff;
    const std::size_t o=static_cast<std::size_t>(code)*64u+static_cast<std::size_t>(y&7)*8u+(x&7);
    return o<chars_->size()?(*chars_)[o]:0;
}
bool PacmanVideo::tileOpaque(u16 code,int x,int y) const {
    if (!mask_) return true;
    code &= 0x3fff;
    const std::size_t o=static_cast<std::size_t>(code)*8u+(y&7);
    return o>=mask_->size() || (((*mask_)[o]>>(7-(x&7)))&1)!=0;
}
u8 PacmanVideo::spritePixel(u16 code,int x,int y) const {
    if(!sprites_||x<0||x>=32||y<0||y>=32)return 0xf;
    code&=0x7ff;
    const std::size_t o=static_cast<std::size_t>(code)*512u+
        static_cast<std::size_t>(y/16)*256u+static_cast<std::size_t>(x/16)*128u+
        static_cast<std::size_t>(y&15)*8u+static_cast<std::size_t>((x&15)>>1);
    if(o>=sprites_->size())return 0xf;
    const u8 v=(*sprites_)[o];
    // System 1's 4bpp layout expresses bitplane offsets in bit units.
    // MAME's bit reader numbers bit 0 as the byte MSB, so x=0 consumes
    // offsets 0..3 (the high nibble) and x=1 consumes offsets 4..7 (the
    // low nibble).  The previous low/high order swapped every adjacent pair
    // of sprite pixels and visibly damaged moving character artwork.
    return (x&1)?static_cast<u8>(v&0x0f):static_cast<u8>(v>>4);
}
u32 PacmanVideo::pen(int idx,const std::array<u8,0x2000>& r,const std::array<u8,0x2000>& g,const std::array<u8,0x2000>& b) const {
    idx&=0x1fff;
    return 0xff000000u|(static_cast<u32>(r[idx])<<16)|(static_cast<u32>(g[idx])<<8)|b[idx];
}

void PacmanVideo::render(const std::array<u8,0x8000>& vr,const std::array<u8,0x20>& ctl,const std::array<u8,0x800>& sr,
                         const std::array<u8,0x2000>& pr,const std::array<u8,0x2000>& pg,const std::array<u8,0x2000>& pb,
                         const std::array<u16,8>& regs,bool flip){
    std::fill(pen_buffer_.begin(),pen_buffer_.end(),0xffff);
    std::fill(priority_.begin(),priority_.end(),0);

    // C116 visibility is a real clipping/blanking window.  Intersect it with
    // the 288x224 raw visible area exactly as the board driver does; an empty
    // window means the output remains the dedicated black pen for this frame.
    // The old fallback-to-full-screen behavior leaked stale/partially prepared
    // tilemaps during boot and scene transitions.
    const int cx0=static_cast<int>(regs[0])-1-73;
    const int cx1=static_cast<int>(regs[1])-2-73;
    const int cy0=static_cast<int>(regs[2])-0x11-16;
    const int cy1=static_cast<int>(regs[3])-0x12-16;
    const int minx=std::max(0,cx0), maxx=std::min(RawWidth-1,cx1);
    const int miny=std::max(0,cy0), maxy=std::min(RawHeight-1,cy1);
    const bool visibleWindow=(minx<=maxx && miny<=maxy);

    // These normalized offsets are exactly the System 1 C123 playfield
    // origins (raw-visible X=73, Y=16 with PF0..3 left=25/27/28/29, top=-8).
    static const int adj[4]={48,46,45,44};
    if(visibleWindow) for(int pri=0;pri<8;pri++){
        for(int layer=0;layer<6;layer++){
            const u8 lc=ctl[0x10+layer];
            if((lc&8)!=0||(lc&7)!=pri)continue;
            const int pal=ctl[0x18+layer]&7;
            const int cols=(layer<4)?64:36;
            const int rows=(layer<3)?64:(layer==3?32:28);
            const int base=(layer==0)?0x0000:(layer==1)?0x2000:(layer==2)?0x4000:(layer==3)?0x6000:(layer==4)?0x7010:0x7810;
            int sx=0,sy=0;
            if(layer<4){sx=(ctl[layer*4]<<8)|ctl[layer*4+1];sy=(ctl[layer*4+2]<<8)|ctl[layer*4+3];}
            const int mapw=cols*8,maph=rows*8;
            for(int y=miny;y<=maxy;y++){
                // MAME's tilemap core flips the *tilemap pixmap* and negates
                // C123 scroll values when flip_screen is active.  That is not
                // equivalent to mirroring the visible coordinate and then
                // adding the original scroll (the old implementation did
                // that, which made Pac-Mania World's playfields scroll in the
                // wrong direction and produced a broken-looking maze).
                //
                // Express the final source coordinate directly in the
                // unflipped C123 map.  For a flipped scrolling layer this is
                // map_size-1-(screen+scroll+hardware_origin).  Fixed layers
                // simply mirror their native 36x28 tile surface.
                const int wy=(layer<4)
                    ? (flip ? ((maph-1-(y+sy+24))&(maph-1)) : ((y+sy+24)&(maph-1)))
                    : (flip ? (RawHeight-1-y) : y);
                const int row=wy>>3,ty=wy&7;
                const int rowbase=base+row*cols*2;
                std::size_t di=static_cast<std::size_t>(y)*RawWidth+minx;
                int cachedOff=-1;
                u8 cachedMask=0;
                const u8* cachedPixels=0;
                for(int x=minx;x<=maxx;x++,di++){
                    const int wx=(layer<4)
                        ? (flip ? ((mapw-1-(x+sx+adj[layer]))&(mapw-1)) : ((x+sx+adj[layer])&(mapw-1)))
                        : (flip ? (RawWidth-1-x) : x);
                    const int col=wx>>3;
                    if(static_cast<unsigned>(col)>=static_cast<unsigned>(cols))continue;
                    const int off=rowbase+col*2;
                    if(static_cast<unsigned>(off+1)>=0x8000u)continue;
                    if(off!=cachedOff){
                        cachedOff=off;
                        const u16 code=static_cast<u16>(((vr[off]<<8)|vr[off+1])&0x3fff);
                        const std::size_t mo=static_cast<std::size_t>(code)*8u+static_cast<std::size_t>(ty);
                        const std::size_t co=static_cast<std::size_t>(code)*64u+static_cast<std::size_t>(ty)*8u;
                        cachedMask=(mask_&&mo<mask_->size())?(*mask_)[mo]:0xff;
                        cachedPixels=(chars_&&co+7<chars_->size())?(&(*chars_)[co]):0;
                    }
                    const int tx=wx&7;
                    if((cachedMask&(0x80u>>tx))==0)continue;
                    const u8 pix=cachedPixels?cachedPixels[tx]:0;
                    pen_buffer_[di]=static_cast<u16>(0x800+pal*0x100+pix);
                    priority_[di]=static_cast<u8>(pri);
                }
            }
        }
    }

    static const int sz[4]={16,8,32,4};
    // Sprites are clipped by the same C116 window as the playfields.
    if(visibleWindow){
        const int xoffs=sr[0x7f5]+((sr[0x7f4]&1)<<8);
        const int yoffs=sr[0x7f7];
        for(int so=0x7e0;so>=0;so-=0x10){
            const u8 a1=sr[so+10],a2=sr[so+14],colorRaw=sr[so+12];
            bool fx=(a1&0x20)!=0,fy=(a2&1)!=0;
            const int sw=sz[(a1>>6)&3],sh=sz[(a2>>1)&3];
            const int tx=(a1&0x18)&~(sw-1),ty=(a2&0x18)&~(sh-1);
            int sx0=sr[so+13]+((colorRaw&1)<<8)+xoffs;
            int sy0=-static_cast<int>(sr[so+15])-sh-yoffs;
            const u16 code=static_cast<u16>(sr[so+11]+((a1&7)<<8));
            const int color=colorRaw>>1,sprPri=(a2>>5)&7;
            if(flip){sx0=-sx0-sw;sy0=-sy0-sh;fx=!fx;fy=!fy;}

            // CUS39/CUS48 buffering delays sprites by one scanline after the
            // flip-screen coordinate transform. Applying this before the flip
            // shifts World Pac-Mania sprites by two pixels vertically.
            sy0+=1;
            sx0=(sx0&0x1ff)-73;
            sy0=(((sy0+16)&0xff)-16)-16;
            for(int yy=0;yy<sh;yy++){
                const int dy=sy0+yy;
                if(dy<miny||dy>maxy)continue;
                const int gy=ty+(fy?(sh-1-yy):yy);
                for(int xx=0;xx<sw;xx++){
                    const int dx=sx0+xx;
                    if(dx<minx||dx>maxx)continue;
                    const int gx=tx+(fx?(sw-1-xx):xx);
                    const u8 pix=spritePixel(code,gx,gy);
                    if(pix==0xf)continue;
                    const std::size_t di=static_cast<std::size_t>(dy)*RawWidth+dx;

                    // Reproduce MAME's priority-bitmap semantics exactly.
                    // Normal sprite pixels use prio_transpen(): bit 31 is
                    // implicitly included in the mask and every non-transparent
                    // source pixel leaves priority code 31, even if a tile hid it.
                    // This preserves front-to-back sprite ordering independently
                    // of sprite-vs-tile priority.
                    //
                    // System 1 shadow sprites are different: prio_transtable()
                    // stores DRAWMODE_SHADOW (2) in the priority bitmap's high
                    // two bits, i.e. OR 0x80, while preserving the underlying tile
                    // priority.  A later normal sprite may therefore draw over a
                    // floor shadow when its tile priority permits it.  Treating a
                    // shadow as priority 31 incorrectly punched sprite-sized holes
                    // in characters that crossed another object's shadow.
                    u8& priCode=priority_[di];
                    const int basePri=priCode&0x1f;
                    const bool blocked=(basePri==31)||(basePri>sprPri);
                    if(color==0x7f){
                        if((priCode&0x80)!=0 || blocked)continue;
                        // C120 shadow table: only tilemap palette entries
                        // 0x800-0xfff are remapped to page +0x800. Sprite palette
                        // entries and all other pens map to themselves.
                        const u16 under=pen_buffer_[di];
                        if(under>=0x800&&under<=0x0fff)pen_buffer_[di]=static_cast<u16>(under+0x800);
                        priCode=static_cast<u8>(priCode|0x80);
                    }else{
                        priCode=31;
                        if(blocked)continue;
                        pen_buffer_[di]=static_cast<u16>(color*16+pix);
                    }
                }
            }
        }
    }

    // Convert palette index -> RGB only once per visible pixel. This both
    // preserves exact palette-page provenance for shadows and removes the
    // repeated RGB packing that previously dominated the renderer profile.
    for(int y=0;y<RawHeight;y++){
        for(int x=0;x<RawWidth;x++){
            const std::size_t si=static_cast<std::size_t>(y)*RawWidth+x;
            const bool inside=visibleWindow && x>=minx&&x<=maxx&&y>=miny&&y<=maxy;
            // screen_update() clears with C116::black_pen(), which is a
            // dedicated non-programmable palette entry (not programmable
            // palette index 0).  Palette entry 0 is brown in Pac-Mania, so
            // treating it as the clear color visibly contaminated uncovered
            // areas of the playfield and intro scenes.
            const u32 rgb=(inside && pen_buffer_[si]!=0xffff)
                ? pen(pen_buffer_[si],pr,pg,pb) : 0xff000000u;
            raw_[si]=rgb;
            const int ox=y,oy=RawWidth-1-x;
            framebuffer_[static_cast<std::size_t>(oy)*NativeWidth+ox]=rgb;
        }
    }
}

} // namespace board_pacmania
