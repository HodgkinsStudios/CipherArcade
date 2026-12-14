#include "KingBallVideo.h"
#include <algorithm>
#include <cmath>
namespace board_kingballoon {
namespace {
static u32 argb(int r,int g,int b){return 0xff000000u|(u32(r)<<16)|(u32(g)<<8)|u32(b);}

// This is the same electrical calculation used by MAME's legacy
// compute_resistor_weights() path for the Galaxian RGB PROM network.
static void resistorWeights(const int* resistors,int count,double* out,double scale){
    for(int n=0;n<count;++n){
        double r0=1.0/470.0; // 470 ohm pulldown on each color channel
        double r1=1.0/1.0e12; // no pullup
        for(int j=0;j<count;++j){
            if(j==n)r1+=1.0/double(resistors[j]);
            else r0+=1.0/double(resistors[j]);
        }
        r0=1.0/r0; r1=1.0/r1;
        out[n]=(224.0*r0/(r1+r0))*scale;
    }
}
}

KingBallVideo::KingBallVideo():flip_x_(false),flip_y_(false),raw_(RawWidth*RawHeight,0xff000000u),framebuffer_(NativeWidth*NativeHeight,0xff000000u){
    chars_.fill(0);sprites_.fill(0);pal_.fill(0xff000000u);
}
void KingBallVideo::reset(){flip_x_=flip_y_=false;std::fill(raw_.begin(),raw_.end(),0xff000000u);std::fill(framebuffer_.begin(),framebuffer_.end(),0xff000000u);}
void KingBallVideo::setGraphicsROM(const std::vector<u8>& v){gfx_=v;decodeGraphics();}
void KingBallVideo::setColorPROM(const std::vector<u8>& v){prom_=v;rebuildPalette();}

void KingBallVideo::decodeGraphics(){
    chars_.fill(0);sprites_.fill(0);
    if(gfx_.size()<0x2000)return;
    // MAME galaxian_charlayout: 8x8, two 0x1000-byte planes, STEP8(0,1), STEP8(0,8).
    for(unsigned code=0;code<512;++code){
        for(int y=0;y<8;++y){
            const std::size_t a=std::size_t(code)*8u+std::size_t(y);
            const u8 p0=gfx_[a],p1=gfx_[0x1000u+a];
            for(int x=0;x<8;++x){
                const int bit=7-x;
                // MAME gfx_element::decode() assigns plane 0 the most-significant pen bit
                // and plane 1 the least-significant pen bit.  Keeping this exact is
                // critical: swapping the planes changes pen 1 <-> pen 2 and therefore
                // changes visible colors even though the shapes still look valid.
                chars_[std::size_t(code)*64u+std::size_t(y)*8u+std::size_t(x)]=
                    u8((((p0>>bit)&1u)<<1)|((p1>>bit)&1u));
            }
        }
    }
    // MAME galaxian_spritelayout: 16x16, x offsets 0..7 then 8*8..8*8+7,
    // y offsets 0*8..7*8 then 16*8..23*8, two 0x1000-byte planes.
    for(unsigned code=0;code<128;++code){
        for(int y=0;y<16;++y)for(int x=0;x<16;++x){
            const int xo=(x<8)?x:(64+(x-8));
            const int yo=(y<8)?(y*8):(128+(y-8)*8);
            const int bo=xo+yo;
            const std::size_t a=std::size_t(code)*32u+std::size_t(bo>>3);
            const int bit=7-(bo&7);
            const u8 p0=gfx_[a],p1=gfx_[0x1000u+a];
            sprites_[std::size_t(code)*256u+std::size_t(y)*16u+std::size_t(x)]=
                u8((((p0>>bit)&1u)<<1)|((p1>>bit)&1u));
        }
    }
}

void KingBallVideo::rebuildPalette(){
    // King & Balloon PCB schematic (Game Plan drawing 02-70102D, sheet 2)
    // confirms the color PROM ladder directly: R/G use 1k,470,220 ohm; B uses
    // 470,220 ohm. Drawing 02-70102D (CPU/sound sheet) confirms 470 ohm
    // pull-downs on all three video outputs. These are the same values used by
    // MAME's Galaxian palette model. Keep 224-level headroom for shell/missile.
    // All channels have a 470 ohm pulldown and share MAME's 224-level headroom.
    // The scaler is chosen from the strongest of the three networks, exactly as
    // compute_resistor_weights(0,224,-1.0,...) does.
    static const int rgbR[3]={1000,470,220};
    static const int blueR[2]={470,220};
    double rw0[3],bw0[2];
    resistorWeights(rgbR,3,rw0,1.0);resistorWeights(blueR,2,bw0,1.0);
    double rsum=rw0[0]+rw0[1]+rw0[2],bsum=bw0[0]+bw0[1];
    const double scale=224.0/std::max(rsum,bsum);
    double rw[3],bw[2];resistorWeights(rgbR,3,rw,scale);resistorWeights(blueR,2,bw,scale);
    for(int i=0;i<32;++i){
        const u8 p=i<int(prom_.size())?prom_[std::size_t(i)]:0;
        // MAME combine_weights() adds the floating-point weights first and rounds
        // the final channel once.  Do not pre-round individual resistor weights;
        // that can make some PROM colors differ by one RGB level.
        const int r=int(rw[0]*((p>>0)&1u)+rw[1]*((p>>1)&1u)+rw[2]*((p>>2)&1u)+0.5);
        const int g=int(rw[0]*((p>>3)&1u)+rw[1]*((p>>4)&1u)+rw[2]*((p>>5)&1u)+0.5);
        const int b=int(bw[0]*((p>>6)&1u)+bw[1]*((p>>7)&1u)+0.5);
        pal_[std::size_t(i)]=argb(r,g,b);
    }
}

u8 KingBallVideo::charPixel(unsigned code,int x,int y) const{return chars_[std::size_t(code&0x1ffu)*64u+std::size_t(y&7)*8u+std::size_t(x&7)];}
u8 KingBallVideo::spritePixel(unsigned code,int x,int y) const{return sprites_[std::size_t(code&0x7fu)*256u+std::size_t(y&15)*16u+std::size_t(x&15)];}
void KingBallVideo::putRaw(int x,int sy,u32 c){if(x<0||x>=256||sy<16||sy>=240)return;raw_[std::size_t(sy-16)*256u+std::size_t(x)]=c;}
void KingBallVideo::beginFrame(){
    std::fill(raw_.begin(),raw_.end(),0xff000000u);
}

void KingBallVideo::renderScanline(int sy,const std::array<u8,0x400>& v,const std::array<u8,0x100>& o){
    if(sy<16||sy>=240)return;
    // Clear exactly this beam row. This makes the scanline routine safe even if
    // it is used independently of beginFrame() and mirrors the black background.
    std::fill(raw_.begin()+std::size_t(sy-16)*256u,
              raw_.begin()+std::size_t(sy-15)*256u,0xff000000u);
    for(int x=0;x<256;++x){
        const int lx=flip_x_?255-x:x,ly=flip_y_?255-sy:sy;
        const int col=(lx>>3)&31,scroll=o[std::size_t(col*2)];
        const int srcy=(ly+scroll)&255,row=(srcy>>3)&31;
        const u8 code=v[std::size_t(row*32+col)],color=o[std::size_t(col*2+1)]&7,p=charPixel(code,lx&7,srcy&7);
        if(p)putRaw(x,sy,pal_[std::size_t(color*4+p)]);
    }
    drawSpritesScanline(sy,o);
    drawBulletsScanline(sy,o);
}

void KingBallVideo::presentFrame(){rotate();}

void KingBallVideo::render(const std::array<u8,0x400>& v,const std::array<u8,0x100>& o){
    beginFrame();
    for(int sy=16;sy<240;++sy)renderScanline(sy,v,o);
    presentFrame();
}

void KingBallVideo::drawSprites(const std::array<u8,0x100>& o){
    const u8* s=&o[0x40];
    for(int n=7;n>=0;--n){
        const u8* b=s+n*4;
        // The real line-buffer counters and MAME implementation are 8-bit.
        // Preserve wraparound before converting to signed drawing coordinates.
        u8 sy8=u8(240-u8(b[0]-u8(n<3?1:0)));
        const unsigned code=b[1]&0x3f;
        bool fx=(b[1]&0x40)!=0,fy=(b[1]&0x80)!=0;const u8 color=b[2]&7;
        u8 sx8=u8(b[3]+1);
        if(flip_x_){sx8=u8(240-sx8);fx=!fx;}
        if(flip_y_){sy8=u8(240-sy8);fy=!fy;}
        const int sx=int(sx8),sy=int(sy8);
        for(int py=0;py<16;++py){
            const int dy=sy+py;if(dy<16||dy>=240)continue;
            for(int px=0;px<16;++px){
                const int dx=sx+px;if(dx<0||dx>=256)continue;if((!flip_x_&&dx<17)||(flip_x_&&dx>238))continue;
                const int gx=fx?15-px:px,gy=fy?15-py:py;const u8 p=spritePixel(code,gx,gy);
                if(p)putRaw(dx,dy,pal_[std::size_t(color*4+p)]);
            }
        }
    }
}
void KingBallVideo::drawBullets(const std::array<u8,0x100>& o){
    const u8* b=&o[0x60];
    for(int y=16;y<240;++y){
        int shell=-1,missile=-1;
        // Flipscreen Y changes the counter value used for the match; the beam is
        // still drawn on the current output scanline. Galaxian bullet X is not
        // transformed by flipscreen X in the hardware/MAME path.
        u8 e=flip_y_?u8((y-1)^255):u8(y-1);
        for(int n=0;n<3;++n)if(u8(b[n*4+1]+e)==0xff)shell=n;
        e=flip_y_?u8(y^255):u8(y);
        for(int n=3;n<8;++n)if(u8(b[n*4+1]+e)==0xff){if(n==7)missile=n;else shell=n;}
        const int ids[2]={shell,missile};
        for(int q=0;q<2;++q){
            const int n=ids[q];if(n<0)continue;
            const int x=255-int(b[n*4+3])-4;const u32 c=n==7?argb(255,255,0):argb(255,255,255);
            for(int k=0;k<4;++k)putRaw(x+k,y,c);
        }
    }
}
void KingBallVideo::drawSpritesScanline(int screenY,const std::array<u8,0x100>& o){
    const u8* s=&o[0x40];
    // Hardware line buffer gives the lower-numbered sprite priority, so draw
    // 7->0 and let later writes replace earlier nontransparent pixels.
    for(int n=7;n>=0;--n){
        const u8* b=s+n*4;
        u8 sy8=u8(240-u8(b[0]-u8(n<3?1:0)));
        const unsigned code=b[1]&0x3f;
        bool fx=(b[1]&0x40)!=0,fy=(b[1]&0x80)!=0;const u8 color=b[2]&7;
        u8 sx8=u8(b[3]+1);
        if(flip_x_){sx8=u8(240-sx8);fx=!fx;}
        if(flip_y_){sy8=u8(240-sy8);fy=!fy;}
        const int py=screenY-int(sy8);
        if(py<0||py>=16)continue;
        const int gy=fy?15-py:py;
        const int sx=int(sx8);
        for(int px=0;px<16;++px){
            const int dx=sx+px;if(dx<0||dx>=256)continue;
            if((!flip_x_&&dx<17)||(flip_x_&&dx>238))continue;
            const int gx=fx?15-px:px;const u8 p=spritePixel(code,gx,gy);
            if(p)putRaw(dx,screenY,pal_[std::size_t(color*4+p)]);
        }
    }
}

void KingBallVideo::drawBulletsScanline(int y,const std::array<u8,0x100>& o){
    const u8* b=&o[0x60];
    int shell=-1,missile=-1;
    u8 e=flip_y_?u8((y-1)^255):u8(y-1);
    for(int n=0;n<3;++n)if(u8(b[n*4+1]+e)==0xff)shell=n;
    e=flip_y_?u8(y^255):u8(y);
    for(int n=3;n<8;++n)if(u8(b[n*4+1]+e)==0xff){if(n==7)missile=n;else shell=n;}
    const int ids[2]={shell,missile};
    for(int q=0;q<2;++q){
        const int n=ids[q];if(n<0)continue;
        const int x=255-int(b[n*4+3])-4;const u32 c=n==7?argb(255,255,0):argb(255,255,255);
        for(int k=0;k<4;++k)putRaw(x+k,y,c);
    }
}

void KingBallVideo::rotate(){for(int y=0;y<224;++y)for(int x=0;x<256;++x){const int dx=223-y,dy=x;framebuffer_[std::size_t(dy)*224u+std::size_t(dx)]=raw_[std::size_t(y)*256u+std::size_t(x)];}}
}
