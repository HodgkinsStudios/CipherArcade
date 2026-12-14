// Created by Jacob Hodgkins.
#include "GalaxianVideo.h"
#include <algorithm>

namespace board_galaxian {

u32 GalaxianVideo::argb(u8 r, u8 g, u8 b) {
    return 0xff000000u | (static_cast<u32>(r) << 16) |
           (static_cast<u32>(g) << 8) | static_cast<u32>(b);
}

u8 GalaxianVideo::bitAt(const std::vector<u8>& data, std::size_t baseByte, int bitOffset) {
    const std::size_t index = baseByte + static_cast<std::size_t>(bitOffset >> 3);
    if (index >= data.size()) return 0;
    return (data[index] & static_cast<u8>(0x80u >> (bitOffset & 7))) ? 1 : 0;
}

GalaxianVideo::GalaxianVideo()
    : flip_x_(false), flip_y_(false), stars_enabled_(false), star_origin_(0),
      last_rendered_scanline_(-1),
      raw_framebuffer_(RawWidth*RawHeight, 0xff000000u),
      framebuffer_(FramebufferWidth*FramebufferHeight, 0xff000000u) {
    char_pixels_.fill(0);
    sprite_pixels_.fill(0);
    palette_.fill(0xff000000u);
    star_palette_.fill(0xff000000u);
    stars_.fill(0);
    rebuildStars();
}

void GalaxianVideo::reset() {
    flip_x_ = false;
    flip_y_ = false;
    stars_enabled_ = false;
    star_origin_ = 0;
    last_rendered_scanline_ = -1;
    std::fill(raw_framebuffer_.begin(), raw_framebuffer_.end(), 0xff000000u);
    std::fill(framebuffer_.begin(), framebuffer_.end(), 0xff000000u);
}

void GalaxianVideo::setGraphicsROM(const std::vector<u8>& data) {
    gfx_ = data;
    rebuildGraphicsCache();
}

void GalaxianVideo::setColorPROM(const std::vector<u8>& data) {
    prom_ = data;
    rebuildPalette();
}

void GalaxianVideo::rebuildGraphicsCache() {
    char_pixels_.fill(0);
    sprite_pixels_.fill(0);
    if (gfx_.size() < 0x1000) return;

    for (int code=0; code<256; ++code) {
        const std::size_t base = static_cast<std::size_t>(code) * 8u;
        for (int y=0; y<8; ++y) for (int x=0; x<8; ++x) {
            const int bit = y*8+x;
            const u8 p0 = bitAt(gfx_, base, bit);
            const u8 p1 = bitAt(gfx_, 0x800u+base, bit);
            char_pixels_[static_cast<std::size_t>(code*64+y*8+x)] = static_cast<u8>(p0 | (p1<<1));
        }
    }

    for (int code=0; code<64; ++code) {
        const std::size_t base = static_cast<std::size_t>(code) * 32u;
        for (int y=0; y<16; ++y) for (int x=0; x<16; ++x) {
            const int xoff = x < 8 ? x : (64 + x - 8);
            const int yoff = y < 8 ? y*8 : (128 + (y-8)*8);
            const int bit = xoff+yoff;
            const u8 p0 = bitAt(gfx_, base, bit);
            const u8 p1 = bitAt(gfx_, 0x800u+base, bit);
            sprite_pixels_[static_cast<std::size_t>(code*256+y*16+x)] = static_cast<u8>(p0 | (p1<<1));
        }
    }
}

void GalaxianVideo::rebuildPalette() {
    palette_.fill(0xff000000u);

    // Exact integer results of MAME's resistor-weight model for Galaxian's
    // 1K/470/220 RGB ladder with a 470-ohm pulldown and RGB_MAXIMUM=224.
    // Using 69/148 for blue fixes the previous slightly over-blue approximation.
    static const int rw[3] = {29, 62, 133};
    static const int bw[2] = {69, 148};
    const std::size_t count = std::min<std::size_t>(palette_.size(), prom_.size());
    for (std::size_t i=0; i<count; ++i) {
        const u8 p = prom_[i];
        const int r = rw[0]*((p>>0)&1) + rw[1]*((p>>1)&1) + rw[2]*((p>>2)&1);
        const int g = rw[0]*((p>>3)&1) + rw[1]*((p>>4)&1) + rw[2]*((p>>5)&1);
        const int b = bw[0]*((p>>6)&1) + bw[1]*((p>>7)&1);
        palette_[i] = argb(static_cast<u8>(r), static_cast<u8>(g), static_cast<u8>(b));
    }

    // Star resistor network: 150-ohm LSB, 100-ohm MSB. These are the same
    // compressed 0/194/214/255 values used by MAME's Galaxian palette model.
    const int minv = 224*130/150;
    const int midv = 224*130/100;
    const int maxv = 224*130/60;
    const int map[4] = {0, minv, minv + (255-minv)*(midv-minv)/(maxv-minv), 255};
    for (int i=0; i<64; ++i) {
        const int r = map[((((i>>4)&1)<<1) | ((i>>5)&1))];
        const int g = map[((((i>>2)&1)<<1) | ((i>>3)&1))];
        const int b = map[((((i>>0)&1)<<1) | ((i>>1)&1))];
        star_palette_[static_cast<std::size_t>(i)] = argb(static_cast<u8>(r), static_cast<u8>(g), static_cast<u8>(b));
    }
}

void GalaxianVideo::rebuildStars() {
    u32 shift = 0;
    for (int i=0; i<StarPeriod; ++i) {
        const int enabled = ((shift & 0x1fe01u) == 0x1fe00u);
        const int color = static_cast<int>((~shift & 0x1f8u) >> 3);
        stars_[static_cast<std::size_t>(i)] = static_cast<u8>(color | (enabled<<7));
        shift = (shift >> 1) | ((((shift >> 12) ^ ~shift) & 1u) << 16);
    }
}

void GalaxianVideo::setStarsEnabled(bool enabled, int rasterY, int rasterMasterX) {
    if (!stars_enabled_ && enabled) {
        // MAME/hardware model: release CLR with the origin equal to zero minus
        // the number of star/master clocks counted so far in this frame.
        int clocks = rasterY*512 + rasterMasterX;
        clocks %= StarPeriod;
        star_origin_ = (StarPeriod - clocks) % StarPeriod;
    }
    stars_enabled_ = enabled;
}

void GalaxianVideo::drawStarsOnLine(int y, std::array<u32,RawWidth>& line) const {
    if (!stars_enabled_) return;

    int starOffs = (star_origin_ + y*512) % StarPeriod;
    for (int x=0; x<LogicalRawWidth; ++x) {
        const bool enableStar = ((y ^ (x>>3)) & 1) != 0;

        // First RNG clock occupies one master-clock pixel.
        const u8 first = stars_[static_cast<std::size_t>(starOffs)];
        if (++starOffs >= StarPeriod) starOffs=0;
        if (enableStar && (first&0x80))
            line[static_cast<std::size_t>(x*3+0)] = star_palette_[first&0x3f];

        // Second RNG clock occupies two master-clock pixels.
        const u8 second = stars_[static_cast<std::size_t>(starOffs)];
        if (++starOffs >= StarPeriod) starOffs=0;
        if (enableStar && (second&0x80)) {
            const u32 c = star_palette_[second&0x3f];
            line[static_cast<std::size_t>(x*3+1)] = c;
            line[static_cast<std::size_t>(x*3+2)] = c;
        }
    }
}

void GalaxianVideo::drawSpritesOnLine(int physicalY, std::array<u32,RawWidth>& line,
                                      const std::array<u8,0x100>& obj) const {
    // Render backwards: lower numbered sprites have priority because the real
    // line buffer can only be written where it still contains zero.
    for (int spr=7; spr>=0; --spr) {
        const int o=0x40+spr*4;
        const u8 adjustedY = static_cast<u8>(obj[static_cast<std::size_t>(o)] - (spr<3 ? 1 : 0));
        u8 sy8 = static_cast<u8>(240 - adjustedY);
        u8 sx8 = static_cast<u8>(obj[static_cast<std::size_t>(o+3)] + 1);
        bool fx = (obj[static_cast<std::size_t>(o+1)] & 0x40)!=0;
        bool fy = (obj[static_cast<std::size_t>(o+1)] & 0x80)!=0;

        if (flip_x_) { sx8 = static_cast<u8>(240-sx8); fx=!fx; }
        if (flip_y_) { sy8 = static_cast<u8>(240-sy8); fy=!fy; }

        const int sy = static_cast<int>(sy8);
        const int sx = static_cast<int>(sx8);
        if (physicalY<sy || physicalY>=sy+16) continue;
        int py=physicalY-sy;
        if (fy) py=15-py;

        const u8 code = obj[static_cast<std::size_t>(o+1)] & 0x3f;
        const u8 color = obj[static_cast<std::size_t>(o+2)] & 7;
        const std::size_t spriteBase = static_cast<std::size_t>(code)*256u + static_cast<std::size_t>(py)*16u;
        for (int px=0; px<16; ++px) {
            const int dx=sx+px;
            // Hardware line-buffer clipping: first 16 pixels plus the +1
            // sprite-vs-tile offset are unavailable.
            if ((!flip_x_ && dx<17) || (flip_x_ && dx>238) || dx<0 || dx>=LogicalRawWidth) continue;
            const int sampleX=fx ? 15-px : px;
            const u8 pix=sprite_pixels_[spriteBase+static_cast<std::size_t>(sampleX)];
            if (!pix) continue;
            const u32 c=palette_[static_cast<std::size_t>((color*4+pix)&31)];
            const std::size_t out=static_cast<std::size_t>(dx*3);
            line[out]=c; line[out+1]=c; line[out+2]=c;
        }
    }
}

void GalaxianVideo::drawBulletsOnLine(int y, std::array<u32,RawWidth>& line,
                                      const std::array<u8,0x100>& obj) const {
    int shell=-1, missile=-1;
    const int base=0x60;
    u8 eff=static_cast<u8>(flip_y_ ? ((y-1)^255) : (y-1));
    for (int which=0; which<3; ++which)
        if (static_cast<u8>(obj[static_cast<std::size_t>(base+which*4+1)]+eff)==0xff) shell=which;

    eff=static_cast<u8>(flip_y_ ? (y^255) : y);
    for (int which=3; which<8; ++which) {
        if (static_cast<u8>(obj[static_cast<std::size_t>(base+which*4+1)]+eff)==0xff) {
            if (which==7) missile=which; else shell=which;
        }
    }

    const int entries[2]={shell,missile};
    for (int e:entries) if (e>=0) {
        const int x=255-static_cast<int>(obj[static_cast<std::size_t>(base+e*4+3)]);
        const u32 c=(e==7)?0xffffff00u:0xffffffffu;
        // Galaxian bullets are *not* geometrically X-flipped by the HFLIP latch
        // in MAME/the schematics path; the previous backend incorrectly did so.
        for (int i=4; i>=1; --i) {
            const int dx=x-i;
            if (dx<0 || dx>=LogicalRawWidth) continue;
            const std::size_t out=static_cast<std::size_t>(dx*3);
            line[out]=c; line[out+1]=c; line[out+2]=c;
        }
    }
}

void GalaxianVideo::renderScanlineOnce(int physicalY,
                                       const std::array<u8,0x400>& vram,
                                       const std::array<u8,0x100>& obj) {
    if (physicalY<16 || physicalY>239) return;
    if (last_rendered_scanline_==physicalY) return;
    renderScanline(physicalY,vram,obj);
    last_rendered_scanline_=physicalY;
}

void GalaxianVideo::renderScanline(int physicalY,
                                   const std::array<u8,0x400>& vram,
                                   const std::array<u8,0x100>& obj) {
    const int dstY=physicalY-16;
    std::array<u32,RawWidth> line;
    line.fill(0xff000000u);
    drawStarsOnLine(physicalY,line);

    // Background tilemap: 32 independently vertically-scrolling columns.
    for (int dx=0; dx<LogicalRawWidth; ++dx) {
        const int logicalX=flip_x_ ? (255-dx) : dx;
        const int col=logicalX>>3;
        const int scroll = static_cast<int>(obj[static_cast<std::size_t>(col*2)]);
        // MAME tilemap semantics apply column scroll after accounting for the
        // global Y flip. In source-space terms this is y+scroll normally, but
        // 255-y+scroll when flipped (not 255-y-scroll).
        const int sy = flip_y_ ? ((255 - physicalY + scroll) & 255)
                               : ((physicalY + scroll) & 255);
        const int row=(sy>>3)&31;
        const int py=sy&7;
        const int px=logicalX&7;
        const u8 code=vram[static_cast<std::size_t>(row*32+col)];
        const u8 color=obj[static_cast<std::size_t>(col*2+1)]&7;
        const u8 pix=char_pixels_[static_cast<std::size_t>(code)*64u + static_cast<std::size_t>(py*8+px)];
        if (!pix) continue;
        const u32 c=palette_[static_cast<std::size_t>((color*4+pix)&31)];
        const std::size_t out=static_cast<std::size_t>(dx*3);
        line[out]=c; line[out+1]=c; line[out+2]=c;
    }

    drawSpritesOnLine(physicalY,line,obj);
    drawBulletsOnLine(physicalY,line,obj);
    std::copy(line.begin(),line.end(),raw_framebuffer_.begin()+static_cast<std::size_t>(dstY*RawWidth));
}

void GalaxianVideo::rotateRawToDisplay() {
    // ROT90 cabinet presentation: 768x224 -> 224x768. This retains the three
    // horizontal master-clock subpixels instead of collapsing the starfield.
    for (int y=0; y<RawHeight; ++y) {
        const int dx=RawHeight-1-y;
        const u32* src=&raw_framebuffer_[static_cast<std::size_t>(y*RawWidth)];
        for (int x=0; x<RawWidth; ++x)
            framebuffer_[static_cast<std::size_t>(x*FramebufferWidth+dx)] = src[x];
    }
}

void GalaxianVideo::finishFrame() {
    rotateRawToDisplay();
    // 2^17 clocks per frame versus a 2^17-1 RNG period gives the hardware's
    // characteristic horizontal star motion. The X flip changes the sign.
    star_origin_ += flip_x_ ? 1 : -1;
    if (star_origin_<0) star_origin_+=StarPeriod;
    if (star_origin_>=StarPeriod) star_origin_-=StarPeriod;
    last_rendered_scanline_=-1;
}

} // namespace board_galaxian
