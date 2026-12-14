// Created by Jacob Hodgkins
#include "JunglerVideo.h"
#include <algorithm>
#include <cmath>

namespace {
std::uint32_t rgb(int r,int g,int b){return 0xff000000u|(std::uint32_t(r)<<16)|(std::uint32_t(g)<<8)|std::uint32_t(b);}

// Small self-contained equivalent of MAME's compute_resistor_weights() for one
// passive resistor ladder.  The return values are the individual bit weights.
template<std::size_t N>
std::array<double,N> resistorWeights(const std::array<int,N>& r,int pulldown,int pullup,double scale){
    std::array<double,N> w{};
    for(std::size_t n=0;n<N;++n){
        double g0=(pulldown==0)?1.0/1.0e12:1.0/double(pulldown);
        double g1=(pullup==0)?1.0/1.0e12:1.0/double(pullup);
        for(std::size_t j=0;j<N;++j){
            if(j==n)g1+=1.0/double(r[j]); else g0+=1.0/double(r[j]);
        }
        const double R0=1.0/g0,R1=1.0/g1;
        w[n]=255.0*R0/(R1+R0);
    }
    if(scale<0.0){double sum=0.0;for(double x:w)sum+=x;scale=255.0/sum;}
    for(double& x:w)x*=scale;
    return w;
}
}

int JunglerVideo::bit(const std::vector<std::uint8_t>& s,int o){if(o<0||std::size_t(o>>3)>=s.size())return 0;return (s[std::size_t(o>>3)]>>(7-(o&7)))&1;}
void JunglerVideo::load(const std::uint8_t* g,std::size_t gn,const std::uint8_t* d,std::size_t dn,const std::uint8_t* p,std::size_t pn,const std::uint8_t* l,std::size_t ln){
    gfx_.assign(g,g+gn);dots_.assign(d,d+dn);lookup_.fill(0);for(std::size_t i=0;i<std::min<std::size_t>(256,ln);++i)lookup_[i]=l[i]&15;
    decodeGraphics();buildPalette(p,pn);buildStars();indexed_.assign(std::size_t(WIDTH)*HEIGHT,0);
}
void JunglerVideo::decodeGraphics(){
    // MAME gfx_jungler layouts, MSB-first bit numbering.
    static constexpr int cxo[8]={64,65,66,67,0,1,2,3};
    for(int code=0;code<256;++code)for(int y=0;y<8;++y)for(int x=0;x<8;++x){
        const int base=code*128+(7-y)*8+cxo[x];
        chars_[std::size_t(code)*64+std::size_t(y)*8+x]=std::uint8_t((bit(gfx_,base+4)<<1)|bit(gfx_,base));
    }
    static constexpr int sxo[16]={64,65,66,67,0,1,2,3,192,193,194,195,128,129,130,131};
    static constexpr int syo[16]={0,8,16,24,32,40,48,56,256,264,272,280,288,296,304,312};
    for(int code=0;code<64;++code)for(int y=0;y<16;++y)for(int x=0;x<16;++x){
        const int base=code*512+syo[y]+sxo[x];
        sprites_[std::size_t(code)*256+std::size_t(y)*16+x]=std::uint8_t((bit(gfx_,base+4)<<1)|bit(gfx_,base));
    }
    for(int code=0;code<8;++code)for(int y=0;y<4;++y)for(int x=0;x<4;++x){
        const int base=code*128+y*32+x*8;
        dots_decoded_[std::size_t(code)*16+std::size_t(y)*4+x]=std::uint8_t((bit(dots_,base+6)<<1)|bit(dots_,base+7));
    }
}
void JunglerVideo::buildPalette(const std::uint8_t* p,std::size_t n){
    // Jungler: the 150/100-ohm star ladder defines the common scaler; the
    // 1k/470/220 R/G and 470/220 B ladders all have 1k pulldowns.
    const auto star=resistorWeights(std::array<int,2>{150,100},0,0,-1.0);
    // Autoscale for the star ladder evaluates to unity, but derive it instead
    // of baking that assumption into the RGB path.
    double star_raw_sum=0.0;
    {
        const auto raw=resistorWeights(std::array<int,2>{150,100},0,0,1.0);
        for(double x:raw)star_raw_sum+=x;
    }
    const double scale=255.0/star_raw_sum;
    const auto rw=resistorWeights(std::array<int,3>{1000,470,220},1000,0,scale);
    const auto bw=resistorWeights(std::array<int,2>{470,220},1000,0,scale);
    for(int i=0;i<32;++i){
        const std::uint8_t v=(std::size_t(i)<n)?p[i]:0;
        const int r=int((v&0x01?rw[0]:0.0)+(v&0x02?rw[1]:0.0)+(v&0x04?rw[2]:0.0)+0.5);
        const int g=int((v&0x08?rw[0]:0.0)+(v&0x10?rw[1]:0.0)+(v&0x20?rw[2]:0.0)+0.5);
        const int b=int((v&0x40?bw[0]:0.0)+(v&0x80?bw[1]:0.0)+0.5);
        colors_[i]=rgb(r,g,b);
    }
    for(int c=0;c<64;++c){
        const int r=int((c&1?star[0]:0.0)+(c&2?star[1]:0.0)+0.5);
        const int g=int((c&4?star[0]:0.0)+(c&8?star[1]:0.0)+0.5);
        const int b=int((c&16?star[0]:0.0)+(c&32?star[1]:0.0)+0.5);
        colors_[32+c]=rgb(r,g,b);
    }
}
void JunglerVideo::buildStars(){stars_.clear();stars_.reserve(256);std::uint32_t gen=0;for(int y=0;y<256;++y)for(int x=0;x<288;++x){gen=(gen<<1)&0x3ffff;int b1=(~int(gen)>>17)&1,b2=(gen>>5)&1;if(b1^b2)gen|=1;if((((~gen)>>16)&1)&&((gen&0xfe)==0xfe)){int c=(~(gen>>8))&0x3f;if(c)stars_.push_back({x,y,c});}}}
void JunglerVideo::drawTileRegion(std::vector<std::uint8_t>& ind,const std::uint8_t* v,int x0,int x1,bool bg,std::uint8_t sx,std::uint8_t sy,bool flip){
    for(int oy=0;oy<HEIGHT;++oy){const int rawY=oy+16;for(int ox=x0;ox<=x1;++ox){
        int screenX=ox,screenY=rawY;if(flip){screenX=287-ox;screenY=255-rawY;}
        int tx,ty,idx;
        if(bg){const int srcx=(screenX+sx)&255,srcy=(screenY+sy)&255;tx=srcx&7;ty=srcy&7;idx=((srcy>>3)<<5)|(srcx>>3);idx+=0x400;}
        else {const int srcx=screenX&63,srcy=screenY&255;tx=srcx&7;ty=srcy&7;idx=((srcy>>3)<<5)|(srcx>>3);}
        const std::uint8_t code=v[idx],at=v[idx+0x800];
        // The character cache is vertically pre-oriented for the ROT90 cabinet
        // presentation, which moves the board-level fixed TILE_FLIPX into that
        // representation. Attribute bits 6/7 remain the dynamic X/Y flips here.
        bool fx=((at>>6)&1)!=0,fy=((at>>7)&1)!=0;if(flip){fx=!fx;fy=!fy;}
        const int pen=charPixel(code,fx?(7-tx):tx,fy?(7-ty):ty);
        ind[std::size_t(oy)*WIDTH+ox]=lookup_[((at&0x3f)<<2)|pen];
    }}
}
void JunglerVideo::drawSprites(std::vector<std::uint8_t>& ind,const std::uint8_t* v,bool flip){
    const std::uint8_t* s=v;const std::uint8_t* s2=v+0x800;for(int off=0x1e;off>=0x14;off-=2){int sx=s[off+1]+((s2[off+1]&0x80)<<1),sy=241-s2[off],color=s2[off+1]&0x3f,code=(s[off]&0xfc)>>2;bool fx=(s[off]&1)!=0,fy=(s[off]&2)!=0;
        if(flip){sx=272-sx;sy=240-sy;fx=!fx;fy=!fy;}
        for(int y=0;y<16;++y){const int ry=sy+y;if(ry<16||ry>239)continue;const int oy=ry-16;for(int x=0;x<16;++x){const int rx=sx+x;if(rx<0||rx>=WIDTH)continue;const int pen=spritePixel(code,fx?15-x:x,fy?15-y:y);const int ci=lookup_[(color<<2)|pen];if(ci==0)continue;ind[std::size_t(oy)*WIDTH+rx]=std::uint8_t(ci);}}
    }
}
void JunglerVideo::drawBullets(std::vector<std::uint8_t>& ind,const std::uint8_t* v,const std::uint8_t* a,bool shadow,bool flip){const std::uint8_t* rx=v+0x20;const std::uint8_t* ry=v+0x820;for(int off=0x14;off<0x20;++off){int x=rx[off]+((~a[off&15]&0x08)<<5),y=253-ry[off],code=(a[off&15]&7)^7;if(flip){x=284-x;y=252-y;}for(int py=0;py<4;++py){const int yy=y+py;if(yy<16||yy>239)continue;for(int px=0;px<4;++px){const int xx=x+px;if(xx<0||xx>=WIDTH)continue;const int pen=dotPixel(code,px,py);if(pen==3)continue;auto& dst=ind[std::size_t(yy-16)*WIDTH+xx];if(!shadow)dst=std::uint8_t(0x10+pen);else if(dst<16)dst=std::uint8_t(dst+16);}}}}
void JunglerVideo::drawStars(std::vector<std::uint8_t>& ind,bool flip){for(const auto&s:stars_){int x=s.x,y=s.y;if(!((y&1)^((x>>3)&1)))continue;if(flip){x=255-x;y=255-y;}if(x<0||x>=WIDTH||y<16||y>239)continue;auto&d=ind[std::size_t(y-16)*WIDTH+x];if(d==0)d=std::uint8_t(32+s.c);}}
void JunglerVideo::render(const std::uint8_t* v,const std::uint8_t* a,std::uint8_t sx,std::uint8_t sy,bool flip,bool stars,std::vector<std::uint32_t>& out){
    if(indexed_.size()!=std::size_t(WIDTH)*HEIGHT)indexed_.assign(std::size_t(WIDTH)*HEIGHT,0);else std::fill(indexed_.begin(),indexed_.end(),0);
    if(!flip){drawTileRegion(indexed_,v,0,223,true,sx,sy,false);drawTileRegion(indexed_,v,224,287,false,0,0,false);}else{drawTileRegion(indexed_,v,64,287,true,sx,sy,true);drawTileRegion(indexed_,v,0,63,false,0,0,true);}
    drawBullets(indexed_,v,a,false,flip);drawSprites(indexed_,v,flip);drawBullets(indexed_,v,a,true,flip);if(stars)drawStars(indexed_,flip);
    out.resize(indexed_.size());for(std::size_t i=0;i<indexed_.size();++i)out[i]=colors_[std::min<int>(95,indexed_[i])];
}
