#include "DonkeyKongVideo.h"
#include <algorithm>
namespace board_donkeykong {
DonkeyKongVideo::DonkeyKongVideo() : rom_(0), framebuffer_(NativeWidth*NativeHeight,0xff000000u) {
    palette_.fill(0xff000000u); decoded_chars_.fill(0); decoded_sprites_.fill(0); tile_color_code_.fill(0);
}
void DonkeyKongVideo::reset() { std::fill(framebuffer_.begin(),framebuffer_.end(),0xff000000u); }
void DonkeyKongVideo::installRom(const EmbeddedDonkeyKongRomSet* rom) { rom_=rom; buildPalette(); buildGraphicsCache(); }

static int clamp8(int v) { return v<0?0:(v>255?255:v); }

namespace {
struct DkRgb { int r, g, b; };

// Electrical model used by the original TKG04 Donkey Kong palette path:
// MB7052 open-collector PROM outputs, per-channel resistor summing network,
// transistor output stage and the Sanyo EZV20 monitor input stage.
static int dkResNet(int inputs, bool blue, bool backgroundTriState=false) {
    const double vcc=5.0;
    const double vBias=5.0;
    const double vOL=0.05; // MB7052/TTL low under the small currents involved.
    const double rBias=blue?680.0:470.0;
    const double resistorsRgb[3]={1000.0,470.0,220.0};
    const double resistorsBlue[2]={470.0,220.0};
    const int count=backgroundTriState?0:(blue?2:3);

    double conductance=0.0;
    double weightedVoltage=0.0;
    for (int bit=0;bit<count;++bit) {
        const double r=blue?resistorsBlue[bit]:resistorsRgb[bit];
        // MB7052 outputs are open collector: a zero sinks through its resistor;
        // a one is high impedance and therefore contributes no conductance.
        if (((inputs>>bit)&1)==0) {
            conductance += 1.0/r;
            weightedVoltage += vOL/r;
        }
    }
    conductance += 1.0/rBias;
    weightedVoltage += vBias/rBias;

    double v=weightedVoltage/conductance;
    // Red/green use a complementary Darlington. Blue uses a single-emitter
    // stage with about a 0.7 V junction drop.
    if (blue) v=std::max(0.0,v-0.7);
    else      v=std::max(0.7,v);

    // Sanyo EZV20 monitor input model: inverter plus the emitter/output limits.
    v=vcc-v;
    v=std::max(0.0,v-0.7);
    v=std::min(v,vcc-1.4);
    v=v/(vcc-1.4)*vcc;
    return clamp8(static_cast<int>(v*255.0/vcc+0.4));
}

static void normalizeDkPalette(std::array<DkRgb,256>& rgb) {
    int ymin=1000*255;
    int ymax=0;
    for (std::size_t i=0;i<rgb.size();++i) {
        const int y=299*rgb[i].r+587*rgb[i].g+114*rgb[i].b;
        ymin=std::min(ymin,y);
        ymax=std::max(ymax,y);
    }
    if (ymax==ymin) return;

    const int tmin=0;
    const int tmax=255;
    for (std::size_t i=0;i<rgb.size();++i) {
        const int y=299*rgb[i].r+587*rgb[i].g+114*rgb[i].b;
        const int u=(rgb[i].b-y/1000)*492/1000;
        const int v=(rgb[i].r-y/1000)*877/1000;
        const int target=tmin+((y-ymin)*(tmax-tmin+1))/(ymax-ymin);
        rgb[i].r=clamp8(target+1140*v/1000);
        rgb[i].g=clamp8(target-395*u/1000-581*v/1000);
        rgb[i].b=clamp8(target+2032*u/1000);
    }
}
} // anonymous namespace

void DonkeyKongVideo::buildPalette() {
    if (!rom_) { palette_.fill(0xff000000u); return; }

    std::array<DkRgb,256> rgb;
    for (int i=0;i<256;++i) {
        const u8 lo=rom_->proms[static_cast<std::size_t>(i)];
        const u8 hi=rom_->proms[static_cast<std::size_t>(0x100+i)];

        // This is the actual PROM wiring. In particular, green is assembled
        // from hi bit 0 as its MSB and lo bits 2..3 as its two low bits.
        const int rbits=(hi>>1)&0x07;
        const int gbits=((hi<<2)&0x04)|((lo>>2)&0x03);
        const int bbits=lo&0x03;
        rgb[static_cast<std::size_t>(i)]={dkResNet(rbits,false),dkResNet(gbits,false),dkResNet(bbits,true)};
    }

    // When color select bits 0 and 1 are both zero, the NOR-controlled PROM
    // output is tri-stated. The resulting pull-up/transistor network is true
    // hardware black, not simply PROM color zero.
    const DkRgb triBlack={dkResNet(1,false,true),dkResNet(1,false,true),dkResNet(1,true,true)};
    for (int i=0;i<256;++i)
        if ((i&0x03)==0) rgb[static_cast<std::size_t>(i)]=triBlack;

    // Match the board-reference palette normalization used for DK: preserve
    // chroma while stretching measured luma across the complete 0..255 range.
    normalizeDkPalette(rgb);

    for (int i=0;i<256;++i) {
        const DkRgb& c=rgb[static_cast<std::size_t>(i)];
        palette_[static_cast<std::size_t>(i)]=0xff000000u |
            (static_cast<u32>(c.r)<<16) | (static_cast<u32>(c.g)<<8) | static_cast<u32>(c.b);
    }
}
void DonkeyKongVideo::buildGraphicsCache() {
    decoded_chars_.fill(0);
    decoded_sprites_.fill(0);
    tile_color_code_.fill(0);
    if (!rom_) return;
    for (int code=0;code<256;++code) {
        for (int y=0;y<8;++y) {
            const std::size_t o=static_cast<std::size_t>(code*8+y);
            // MAME's gfx_8x8x2_planar layout lists the upper half first.
            // Plane 0 is decoded into the most-significant pen bit, so the
            // 0x0800 half contributes bit 1 and the 0x0000 half contributes bit 0.
            const u8 planeMsb=rom_->chars[0x800+o];
            const u8 planeLsb=rom_->chars[o];
            for (int x=0;x<8;++x) {
                const int bit=7-x;
                decoded_chars_[static_cast<std::size_t>(code*64+y*8+x)]=
                    static_cast<u8>((((planeMsb>>bit)&1)<<1)|((planeLsb>>bit)&1));
            }
        }
    }
    for (int code=0;code<128;++code) {
        for (int y=0;y<16;++y) {
            for (int x=0;x<16;++x) {
                const int half=x>=8?1:0, xx=x&7, bit=7-xx;
                const std::size_t q=static_cast<std::size_t>(half?0x800:0);
                const std::size_t o=static_cast<std::size_t>(code*16+y)+q;
                // DK's sprite layout uses the same plane significance: the
                // second 0x1000 half is plane 0/MSB and the first half is LSB.
                const u8 planeMsb=rom_->sprites[0x1000+o];
                const u8 planeLsb=rom_->sprites[o];
                decoded_sprites_[static_cast<std::size_t>(code*256+y*16+x)]=
                    static_cast<u8>((((planeMsb>>bit)&1)<<1)|((planeLsb>>bit)&1));
            }
        }
    }
    const u8* codes=&rom_->proms[0x200];
    for (int idx=0;idx<0x400;++idx)
        tile_color_code_[static_cast<std::size_t>(idx)]=
            static_cast<u8>(codes[(idx%32)+32*((idx/32)/4)]&0x0f);
}

u8 DonkeyKongVideo::charPixel(int code,int x,int y) const {
    if (code<0 || code>=256 || x<0 || x>=8 || y<0 || y>=8) return 0;
    return decoded_chars_[static_cast<std::size_t>(code*64+y*8+x)];
}
u8 DonkeyKongVideo::spritePixel(int code,int x,int y) const {
    if (code<0 || code>=128 || x<0 || x>=16 || y<0 || y>=16) return 0;
    return decoded_sprites_[static_cast<std::size_t>(code*256+y*16+x)];
}

void DonkeyKongVideo::renderScanline(int rawScanline,
                                      const std::array<u8,0x400>& videoRam,
                                      const std::array<u8,0x400>& spriteRam,
                                      int paletteBank,int spriteBank,bool flipScreen) {
    if (!rom_ || rawScanline<0 || rawScanline>255) return;

    std::array<u8,256> line;
    // The background tilemap is physically flipped as a whole in cocktail
    // mode, including each tile's pixel coordinates.
    for (int rx=0;rx<256;++rx) {
        const int sourceX=flipScreen ? 255-rx : rx;
        const int sourceY=flipScreen ? 255-rawScanline : rawScanline;
        const int tx=sourceX>>3;
        const int ty=sourceY>>3;
        const int idx=ty*32+tx;
        const int color=tile_color_code_[static_cast<std::size_t>(idx)]+16*(paletteBank&3);
        const int code=videoRam[static_cast<std::size_t>(idx)];
        const u8 pen=charPixel(code,sourceX&7,sourceY&7);
        line[static_cast<std::size_t>(rx)]=static_cast<u8>((color*4+pen)&0xff);
    }

    // Real DK hardware preselects at most sixteen sprites for each scanline
    // into its 64x9 line buffer. Selection order is sprite-RAM order and x is
    // eight-bit, so graphics naturally wrap across the horizontal boundary.
    int scanlineVf=(rawScanline-1)&0xff;
    int scanlineVfc=scanlineVf;
    const int addY=flipScreen?0xf7:0xf9;
    const int addX=0xf7;
    if (flipScreen) { scanlineVf^=0xff; scanlineVfc^=0xff; }

    const int base=(spriteBank&1)<<9;
    int selected=0;
    for (int off=base; selected<16 && off<base+0x200; off+=4) {
        int y=spriteRam[static_cast<std::size_t>(off&0x3ff)];
        if (((y+addY+1+scanlineVf)&0xf0)!=0xf0) continue;

        int code=spriteRam[static_cast<std::size_t>((off+1)&0x3ff)]&0x7f;
        const u8 attr=spriteRam[static_cast<std::size_t>((off+2)&0x3ff)];
        // The common Nintendo draw path can add 0x80 from attribute bit 6,
        // but the original DK gfx2 region decodes exactly 128 elements. MAME's
        // gfx_element wraps the final code modulo that element count; mirror
        // that behavior explicitly instead of treating code 128..255 as blank.
        code=(code+((attr&0x40)<<1))&0x7f;
        const int color=(attr&0x0f)+16*(paletteBank&3);
        bool flipX=(attr&0x80)!=0;
        const bool flipY=(spriteRam[static_cast<std::size_t>((off+1)&0x3ff)]&0x80)!=0;

        int x=(spriteRam[static_cast<std::size_t>((off+3)&0x3ff)]+addX+1)&0xff;
        if (flipScreen) { x=(x^0xff)-15; flipX=!flipX; }
        y=rawScanline-((y+addY+1+scanlineVfc)&0x0f);
        const int py=rawScanline-y; // guaranteed 0..15 by the preselection equation
        const int sourceY=flipY?15-py:py;

        for (int px=0;px<16;++px) {
            const int sourceX=flipX?15-px:px;
            const u8 pen=spritePixel(code,sourceX,sourceY);
            if ((pen&3)==0) continue;
            const int drawX=(x+px)&0xff;
            line[static_cast<std::size_t>(drawX)]=static_cast<u8>((color*4+pen)&0xff);
        }
        ++selected;
    }

    // The cabinet monitor is mounted rotated. Only raw scanlines 16..239 are
    // visible; convert this completed hardware line to our upright 224x256 UI.
    if (rawScanline>=16 && rawScanline<=239) {
        const int dx=rawScanline-16;
        for (int rx=0;rx<256;++rx) {
            const int dy=255-rx;
            framebuffer_[static_cast<std::size_t>(dy*NativeWidth+dx)]=palette_[line[static_cast<std::size_t>(rx)]];
        }
    }
}

void DonkeyKongVideo::render(const std::array<u8,0x400>& videoRam,
                             const std::array<u8,0x400>& spriteRam,
                             int paletteBank,int spriteBank,bool flipScreen) {
    if (!rom_) return;
    for (int line=0;line<256;++line)
        renderScanline(line,videoRam,spriteRam,paletteBank,spriteBank,flipScreen);
}
} // namespace board_donkeykong
