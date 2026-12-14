#include "MarioVideo.h"
#include "../core/Timing.h"
#include <algorithm>
namespace board_mariobros {
MarioVideo::MarioVideo() : framebuffer_(NativeWidth*NativeHeight,0xff000000u) { reset(); }
void MarioVideo::reset(){gfx_bank_=palette_bank_=flip_screen_=false;standard_monitor_=false;scroll_y_=17;framebuffer_.assign(NativeWidth*NativeHeight,0xff000000u);if(!palette_prom_.empty())rebuildPalette();}
bool MarioVideo::installROMs(const std::vector<u8>& c,const std::vector<u8>& s,const std::vector<u8>& p){
    if (c.size()!=0x2000 || s.size()!=0x6000 || p.size()!=0x200) return false;
    chars_rom_=c;
    sprites_rom_=s;
    palette_prom_=p;
    rebuildGraphics();
    rebuildPalette();
    return true;
}
void MarioVideo::rebuildGraphics(){
    // MAME gfx_layout bit offsets are MSB-first.  In its decoder the first
    // declared plane becomes the highest-order pixel bit.  Mario's char
    // planes are { second 4 KiB, first 4 KiB }; sprite planes are
    // { 0x4000, 0x2000, 0x0000 }.
    for (int code=0; code<512; ++code) {
        for (int y=0; y<8; ++y) {
            const u8 plane0 = chars_rom_[code*8+y];
            const u8 plane1 = chars_rom_[0x1000+code*8+y];
            for (int x=0; x<8; ++x) {
                const int bit=7-x;
                chars_decoded_[code*64+y*8+x]=static_cast<u8>(
                    ((plane0>>bit)&1) | (((plane1>>bit)&1)<<1));
            }
        }
    }

    for (int code=0; code<256; ++code) {
        for (int y=0; y<16; ++y) {
            for (int x=0; x<16; ++x) {
                const int half=(x>=8)?0x1000:0;
                const int bit=7-(x&7);
                const int row=half+code*16+y;
                const u8 p0=sprites_rom_[0x0000+row];
                const u8 p1=sprites_rom_[0x2000+row];
                const u8 p2=sprites_rom_[0x4000+row];
                sprites_decoded_[code*256+y*16+x]=static_cast<u8>(
                    ((p0>>bit)&1) | (((p1>>bit)&1)<<1) | (((p2>>bit)&1)<<2));
            }
        }
    }
}
namespace {

// Electrical model matching MAME's current res_net implementation for
// Nintendo's Mario Bros palette network.  The MB7052 PROM outputs are treated
// as TTL outputs (VOL=50 mV, VOH=4 V, ~50 ohm high-state source resistance).
// R/G use the board's Darlington stage; blue uses the emitter stage.
static int marioResNetChannel(int inputs, bool blue, bool sanyoMonitor) {
    const double resistorsRGB[3] = {1000.0, 470.0, 220.0};
    const double resistorsB[2] = {470.0, 220.0};
    const double* resistors = blue ? resistorsB : resistorsRGB;
    const int count = blue ? 2 : 3;
    const double rBias = blue ? 680.0 : 470.0;
    const double minOut = blue ? 0.0 : 0.7;
    const double cut = blue ? 0.7 : 0.0;
    const double vcc = 5.0;
    const double vBias = 5.0;
    const double vOL = 0.05;
    const double vOH = 4.0;
    const double ttlHighResistance = 50.0;

    double conductance = 0.0;
    double weightedVoltage = 0.0;
    bool openCollector = false;

    // Low inputs first.
    for (int i = 0; i < count; ++i) {
        if (((inputs >> i) & 1) == 0) {
            conductance += 1.0 / resistors[i];
            weightedVoltage += vOL / resistors[i];
        }
    }

    // Board bias resistor.
    conductance += 1.0 / rBias;
    weightedVoltage += vBias / rBias;

    // With TTL-output PROMs a sufficiently high low-pass solution makes high
    // outputs effectively high impedance.  This mirrors resnet.cpp's MB7052
    // handling rather than assuming ideal logic levels.
    if (weightedVoltage / conductance > vOH)
        openCollector = true;

    // High inputs.
    if (!openCollector) {
        for (int i = 0; i < count; ++i) {
            if ((inputs >> i) & 1) {
                const double r = resistors[i] + ttlHighResistance;
                conductance += 1.0 / r;
                weightedVoltage += vOH / r;
            }
        }
    }

    double voltage = weightedVoltage / conductance;
    voltage = std::max(minOut, voltage - cut);

    // Nintendo cabinets use the inverting Sanyo EZV20 monitor path.  The
    // second half of the PROM is intended for a conventional monitor and does
    // not receive this transfer function.
    if (sanyoMonitor) {
        voltage = vcc - voltage;
        voltage = std::max(0.0, voltage - 0.7);
        voltage = std::min(voltage, vcc - 1.4);
        voltage = (voltage / (vcc - 1.4)) * vcc;
    }

    int value = static_cast<int>(voltage * 255.0 / vcc + 0.4);
    if (value < 0) value = 0;
    if (value > 255) value = 255;
    return value;
}

static int clamp8(int value) {
    return value < 0 ? 0 : (value > 255 ? 255 : value);
}

} // anonymous namespace

void MarioVideo::rebuildPalette(){
    if(palette_prom_.size()!=0x200) return;

    const int base=standard_monitor_?0x100:0;
    const bool sanyo=!standard_monitor_;
    std::array<int,256> rr;
    std::array<int,256> gg;
    std::array<int,256> bb;

    for(int i=0;i<256;++i){
        const u8 prom=palette_prom_[base+i];
        rr[i]=marioResNetChannel((prom>>5)&0x07,false,sanyo);
        gg[i]=marioResNetChannel((prom>>2)&0x07,false,sanyo);
        bb[i]=marioResNetChannel(prom&0x03,true,sanyo);
    }

    // palette_t::normalize_range(0,255) from MAME.  It normalizes luminance
    // while retaining chroma in YUV space; reproducing it here prevents the
    // resistor model from being followed by an arbitrary hand-tuned contrast
    // stretch.
    int ymin=1000*255, ymax=0;
    for(int i=0;i<256;++i){
        const int y=299*rr[i]+587*gg[i]+114*bb[i];
        ymin=std::min(ymin,y);
        ymax=std::max(ymax,y);
    }
    if(ymax==ymin){
        for(int i=0;i<256;++i)
            palette_[i]=0xff000000u|(static_cast<u32>(rr[i])<<16)|(static_cast<u32>(gg[i])<<8)|static_cast<u32>(bb[i]);
    }else{
        // MAME palette_t::normalize_range() defaults lum_min/lum_max to -1,
        // so the target range is the rounded measured luminance range, not
        // an artificial 0..255 stretch.  Using 0..255 here noticeably
        // over-contrasted and shifted Mario Bros colors.
        const int tmin=(ymin+500)/1000;
        const int tmax=(ymax+500)/1000;
        for(int i=0;i<256;++i){
            const int y=299*rr[i]+587*gg[i]+114*bb[i];
            const int u=(bb[i]-y/1000)*492/1000;
            const int v=(rr[i]-y/1000)*877/1000;
            const int target=tmin+((y-ymin)*(tmax-tmin+1))/(ymax-ymin);
            const int r=clamp8(target+1140*v/1000);
            const int g=clamp8(target-395*u/1000-581*v/1000);
            const int b=clamp8(target+2032*u/1000);
            palette_[i]=0xff000000u|(static_cast<u32>(r)<<16)|(static_cast<u32>(g)<<8)|static_cast<u32>(b);
        }
    }
    rebuildColoredChars();
}
void MarioVideo::rebuildColoredChars(){
    for(int pb=0;pb<2;++pb){
        for(int code=0;code<512;++code){
            const int color=8+((code&0xff)>>5)+(pb?16:0);
            const std::size_t dst=(static_cast<std::size_t>(pb)*512u+static_cast<std::size_t>(code))*64u;
            const std::size_t src=static_cast<std::size_t>(code)*64u;
            for(int p=0;p<64;++p)
                colored_chars_[dst+static_cast<std::size_t>(p)]=palette_[((color*8)+chars_decoded_[src+static_cast<std::size_t>(p)])&255];
        }
    }
}
u8 MarioVideo::charPixel(int code,int x,int y)const{return chars_decoded_[(code&511)*64+(y&7)*8+(x&7)];}
u8 MarioVideo::spritePixel(int code,int x,int y)const{return sprites_decoded_[(code&255)*256+(y&15)*16+(x&15)];}
void MarioVideo::putRaw(int x,int rawY,u8 pen,bool transparent){if(x<0||x>=256||rawY<MarioTiming::VisibleYStart||rawY>=MarioTiming::VisibleYEnd)return;if(transparent&&pen==0)return;framebuffer_[(rawY-MarioTiming::VisibleYStart)*256+x]=palette_[pen];}
void MarioVideo::renderScanline(int rawY,const std::array<u8,0x400>& vr,const std::array<u8,0x400>& sr){
    if(rawY<MarioTiming::VisibleYStart || rawY>=MarioTiming::VisibleYEnd) return;

    // Background tilemap.  TILEMAP_SCAN_ROWS, 8x8, 32x32 with the Mario
    // hardware's fixed +17 vertical scroll bias.  Drawing a physical line at
    // a time preserves scroll/gfx/palette/flip changes made during a frame.
    const int outY=rawY-MarioTiming::VisibleYStart;
    int sy=(rawY+scroll_y_)&255;
    if(flip_screen_) sy=(255-rawY+scroll_y_)&255;
    const int row=(sy>>3)&31;
    const int py=sy&7;
    u32* const dst=&framebuffer_[static_cast<std::size_t>(outY)*256u];

    if(!flip_screen_){
        for(int col=0;col<32;++col){
            const u8 cell=vr[row*32+col];
            const int code=cell+(gfx_bank_?256:0);
            const std::size_t src=((static_cast<std::size_t>(palette_bank_?1:0)*512u+
                static_cast<std::size_t>(code))*64u)+static_cast<std::size_t>(py)*8u;
            std::copy_n(&colored_chars_[src],8,dst+col*8);
        }
    }else{
        for(int x=0;x<256;++x){
            const int sx=255-x;
            const int col=(sx>>3)&31;
            const int px=sx&7;
            const u8 cell=vr[row*32+col];
            const int code=cell+(gfx_bank_?256:0);
            const std::size_t src=((static_cast<std::size_t>(palette_bank_?1:0)*512u+
                static_cast<std::size_t>(code))*64u)+static_cast<std::size_t>(py)*8u+
                static_cast<std::size_t>(px);
            dst[x]=colored_chars_[src];
        }
    }

    // Mario uses the same Nintendo scanline sprite-buffering family as DK.
    // The hardware preselects at most 16 sprites for a scanline and uses
    // 8-bit X arithmetic, so sprites wrap horizontally instead of clipping.
    // MAME's Mario driver still has this as a TODO; the selector equations are
    // documented in the sibling DK implementation and in Mario's own sprite
    // positioning comments.  Mario's attribute byte layout differs, so keep
    // its code/color/flip extraction here.
    int scanline_vf=(rawY-1)&0xff;
    int scanline_vfc=scanline_vf;
    const bool screenFlip=flip_screen_;
    const int add_y=screenFlip?0xf7:0xf9;
    const int add_x=0xf7;
    if(screenFlip){
        scanline_vf^=0xff;
        scanline_vfc^=0xff;
    }

    int selected=0;
    for(int off=0; off<0x400 && selected<16; off+=4){
        const int spriteY=sr[off+0];
        // Mario's current reference renderer treats Y=0 as an inactive sprite
        // entry.  Preserve that convention when applying the DK-family line
        // buffer selector so cleared/stale RAM can never consume a line-buffer
        // slot or expose sprite code 0.
        if(spriteY==0) continue;
        const int phase=(spriteY+add_y+1+scanline_vf)&0xff;
        if((phase&0xf0)!=0xf0) continue;

        int x=(static_cast<int>(sr[off+3])+add_x+1)&0xff;
        bool fx=(sr[off+1]&0x80)!=0;
        const bool fy=(sr[off+1]&0x40)!=0;
        if(screenFlip){
            x=(x^0xff)-15;
            fx=!fx;
        }

        // The low nibble is the line-buffer row within this 16-line sprite.
        // When screen-flipped the inverted scanline counter itself reverses
        // vertical traversal, matching the hardware selector.
        int spriteLine=(spriteY+add_y+1+scanline_vfc)&0x0f;
        if(fy) spriteLine=15-spriteLine;

        const int code=sr[off+2];
        const int color=(sr[off+1]&0x0f)+(palette_bank_?16:0);
        for(int px=0;px<16;++px){
            const int qx=fx?15-px:px;
            const u8 pen=spritePixel(code,qx,spriteLine);
            if(!pen) continue;

            // 8-bit horizontal position counters wrap at the screen edge.
            const int screenX=static_cast<int>(static_cast<unsigned>(x+px)&0xffu);
            dst[screenX]=palette_[((color*8)+pen)&255];
        }
        ++selected;
    }
}

void MarioVideo::render(const std::array<u8,0x400>& vr,const std::array<u8,0x400>& sr){
    for(int rawY=MarioTiming::VisibleYStart;rawY<MarioTiming::VisibleYEnd;++rawY)
        renderScanline(rawY,vr,sr);
}

}
