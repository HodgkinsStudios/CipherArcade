#include "DigDugVideo.h"
#include "../core/Bus.h"
#include <algorithm>

namespace board_digdug {

DigDugVideo::DigDugVideo() : bus_(0), framebuffer_(NativeWidth*NativeHeight,0xff000000u) { reset(); }

void DigDugVideo::reset() { latch_.fill(0); std::fill(framebuffer_.begin(),framebuffer_.end(),0xff000000u); }
void DigDugVideo::setCharacterROM(const std::vector<u8>& r){char_rom_=r;}
void DigDugVideo::setSpriteROM(const std::vector<u8>& r){sprite_rom_=r;}
void DigDugVideo::setBackgroundROM(const std::vector<u8>& r){bg_rom_=r;}
void DigDugVideo::setBackgroundMapROM(const std::vector<u8>& r){bgmap_rom_=r;}
void DigDugVideo::setSpriteLookupPROM(const std::vector<u8>& r){sprite_lookup_=r;}
void DigDugVideo::setBackgroundLookupPROM(const std::vector<u8>& r){bg_lookup_=r;}
void DigDugVideo::setLatches(const std::array<u8,8>& l){latch_=l;}

void DigDugVideo::setPalettePROM(const std::vector<u8>& p) {
    palette_prom_=p; palette_.fill(0xff000000u);
    for (int i=0;i<32 && i<(int)p.size();++i) {
        const u8 v=p[i];
        // 1k/470/220 resistor ladder. Integer weights closely match the analog network.
        const int r=0x21*((v>>0)&1)+0x47*((v>>1)&1)+0x97*((v>>2)&1);
        const int g=0x21*((v>>3)&1)+0x47*((v>>4)&1)+0x97*((v>>5)&1);
        const int b=0x51*((v>>6)&1)+0xae*((v>>7)&1);
        palette_[i]=0xff000000u | (static_cast<u32>(r)<<16) | (static_cast<u32>(g)<<8) | static_cast<u32>(b);
    }
}

int DigDugVideo::tilemapIndex(int col,int row) {
    row += 2;
    int c=col-2;
    if (c & 0x20) return row + ((c & 0x1f)<<5);
    return c + (row<<5);
}

int DigDugVideo::bit(const std::vector<u8>& d,int bi) {
    if (bi<0 || static_cast<std::size_t>(bi>>3)>=d.size()) return 0;
    return (d[bi>>3] >> (7-(bi&7))) & 1;
}

int DigDugVideo::charPixel(int code,int x,int y) const {
    code &= 0xff;
    const int base=code*64;
    // Dig Dug alpha characters are stored with the X bit order reversed:
    // x offsets are 7,6,5,4,3,2,1,0 in the original hardware layout.
    return bit(char_rom_,base+y*8+(7-x));
}

int DigDugVideo::bgPixel(int code,int x,int y) const {
    code &= 0xff;
    // MAME charlayout_2bpp: planes 0/4; x = second byte group then first group.
    static const int xo[8]={64,65,66,67,0,1,2,3};
    const int base=code*128;
    const int o=base+y*8+xo[x];
    return (bit(bg_rom_,o)<<1) | bit(bg_rom_,o+4);
}

int DigDugVideo::spritePixel(int code,int x,int y) const {
    code &= 0xff;
    static const int xo[16]={0,1,2,3,64,65,66,67,128,129,130,131,192,193,194,195};
    static const int yo[16]={0,8,16,24,32,40,48,56,256,264,272,280,288,296,304,312};
    const int base=code*512;
    const int o=base+xo[x]+yo[y];
    return (bit(sprite_rom_,o)<<1) | bit(sprite_rom_,o+4);
}

u32 DigDugVideo::indirectColor(int idx) const { return palette_[idx&31]; }

void DigDugVideo::drawBackground(std::vector<u32>& raw) const {
    if (!bus_ || bgmap_rom_.size()<0x1000) return;
    const int bgSelect=(latch_[0]?1:0)|(latch_[1]?2:0);
    const bool disable=latch_[3]!=0;
    const int bank=(latch_[4]?0x10:0)|(latch_[5]?0x20:0);
    const bool flip=latch_[7]!=0;
    for(int row=0;row<28;++row) for(int col=0;col<36;++col) {
        int ti=tilemapIndex(col,row)&0x3ff;
        const u8 entry=bgmap_rom_[ti | (bgSelect<<10)];
        const int color=(disable?0x0f:(entry>>4))|bank;
        const int code=entry;
        for(int py=0;py<8;++py) for(int px=0;px<8;++px) {
            const int pix=bgPixel(code,px,py);
            int indirect=0;
            const int li=((color&0x3f)<<2)|(pix&3);
            if (li<(int)bg_lookup_.size()) indirect=bg_lookup_[li]&0x0f;
            int x=col*8+px, y=row*8+py;
            if(flip){x=RawWidth-1-x;y=RawHeight-1-y;}
            if(x>=0&&x<RawWidth&&y>=0&&y<RawHeight) raw[y*RawWidth+x]=indirectColor(indirect);
        }
    }
}

void DigDugVideo::drawForeground(std::vector<u32>& raw) const {
    if(!bus_) return;
    const std::array<u8,0x400>& vr=bus_->videoRam();
    const bool colorMode=latch_[2]!=0, flip=latch_[7]!=0;
    for(int row=0;row<28;++row) for(int col=0;col<36;++col) {
        const int ti=tilemapIndex(col,row)&0x3ff;
        const u8 c=vr[ti];
        const int color=colorMode?(c&0x0f):(((c>>4)&0x0e)|((c>>3)&2));
        const int code=(c&0x7f)|(flip?0x80:0);
        for(int py=0;py<8;++py) for(int px=0;px<8;++px) {
            int spx=px;
            if(flip) spx=7-px; // TILE_FLIPX compensates the hardware's flipped charset
            const int pix=charPixel(code,spx,py);
            if(!pix) continue; // transparent pen 0
            int x=col*8+px,y=row*8+py;
            if(flip){x=RawWidth-1-x;y=RawHeight-1-y;}
            if(x>=0&&x<RawWidth&&y>=0&&y<RawHeight) raw[y*RawWidth+x]=indirectColor(color&15);
        }
    }
}

void DigDugVideo::drawSpriteTile(std::vector<u32>& raw,int code,int color,int sx,int sy,bool fx,bool fy) const {
    for(int py=0;py<16;++py) for(int px=0;px<16;++px) {
        const int pix=spritePixel(code,fx?(15-px):px,fy?(15-py):py);
        const int li=((color&0x3f)<<2)|(pix&3);
        int indirect=0x1f;
        if(li<(int)sprite_lookup_.size()) indirect=(sprite_lookup_[li]&0x0f)|0x10;
        if(indirect==0x1f) continue;
        const int x=sx+px,y=sy+py;
        if(x<16||x>271||y<0||y>=RawHeight) continue;
        raw[y*RawWidth+x]=indirectColor(indirect);
    }
}

void DigDugVideo::drawSprites(std::vector<u32>& raw) const {
    if(!bus_) return;
    const std::array<u8,0x400>& obj=bus_->objectRam();
    const std::array<u8,0x400>& pos=bus_->positionRam();
    const std::array<u8,0x400>& flp=bus_->flipRam();
    static const int go[2][2]={{0,1},{2,3}};
    const bool screenFlip=latch_[7]!=0;
    for(int offs=0;offs<0x80;offs+=2) {
        int sprite=obj[0x380+offs];
        const int color=obj[0x380+offs+1]&0x3f;
        int sx=static_cast<int>(pos[0x380+offs+1])-39;
        int sy=256-static_cast<int>(pos[0x380+offs])+1;
        int fx=flp[0x380+offs]&1;
        int fy=(flp[0x380+offs]>>1)&1;
        const int size=(sprite>>7)&1;
        if(size) sprite=(sprite&0xc0)|((sprite&~0xc0)<<2);
        sy-=16*size;
        sy=(sy&0xff)-32;
        if(screenFlip){fx^=1;fy^=1;}
        for(int y=0;y<=size;++y) for(int x=0;x<=size;++x) {
            const int code=sprite+go[y^(size*fy)][x^(size*fx)];
            const int dx=(sx+16*x)&0xff, dy=sy+16*y;
            // The hardware flip signal changes sprite pixel orientation only;
            // the sprite address generator continues to supply the same positions.
            drawSpriteTile(raw,code,color,dx,dy,fx!=0,fy!=0);
            drawSpriteTile(raw,code,color,dx+0x100,dy,fx!=0,fy!=0);
        }
    }
}

void DigDugVideo::rotateToNative(const std::vector<u32>& raw) {
    for(int y=0;y<RawHeight;++y) for(int x=0;x<RawWidth;++x) {
        const int nx=RawHeight-1-y;
        const int ny=x;
        framebuffer_[ny*NativeWidth+nx]=raw[y*RawWidth+x];
    }
}

void DigDugVideo::renderFrame() {
    std::vector<u32> raw(RawWidth*RawHeight,indirectColor(0));
    drawBackground(raw); drawForeground(raw); drawSprites(raw); rotateToNative(raw);
}

DigDugVideoStateSnapshot DigDugVideo::captureState() const {
    DigDugVideoStateSnapshot s; s.latch=latch_; s.framebuffer=framebuffer_; return s;
}

bool DigDugVideo::restoreState(const DigDugVideoStateSnapshot& s) {
    if(s.framebuffer.size()!=framebuffer_.size()) return false;
    latch_=s.latch; framebuffer_=s.framebuffer; return true;
}

bool DigDugVideo::restoreDisplayFramebuffer(const std::vector<u32>& framebuffer) {
    if(framebuffer.size()!=framebuffer_.size()) return false;
    framebuffer_=framebuffer; return true;
}

u64 DigDugVideo::frameHash() const {
    u64 h=1469598103934665603ULL;
    for(std::size_t i=0;i<framebuffer_.size();++i){u32 v=framebuffer_[i];for(int b=0;b<4;++b){h^=(v>>(b*8))&0xff;h*=1099511628211ULL;}}
    return h;
}

} // namespace board_digdug
