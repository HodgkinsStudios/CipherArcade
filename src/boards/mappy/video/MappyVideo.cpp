// Created by Jacob Hodgkins
#include "MappyVideo.h"
#include <algorithm>
#include <cstring>
namespace board_mappy {
namespace {
static int weighted(int bits,const int*ohm,int n){double sum=0,max=0;for(int i=0;i<n;++i){const double w=1.0/ohm[i];max+=w;if(bits&(1<<i))sum+=w;}return int(sum/max*255.0+0.5);}
}
MappyVideo::MappyVideo():fb_(NativeWidth*NativeHeight,0xff000000u),ready_(false){physical_.fill(0xff000000u);rgb_.fill(0xff000000u);clut_.fill(0);slut_.fill(0);scanMap_.fill(0);}
void MappyVideo::reset(){std::fill(fb_.begin(),fb_.end(),0xff000000u);physical_.fill(0xff000000u);}
int MappyVideo::scan(int col,int row)const{col-=2;if(col&0x20){if(row&0x20)return 0x7ff;return ((row+2)&15)+(row&0x10)+((col&3)<<5)+0x780;}return col+(row<<5);}
u8 MappyVideo::tilePixel(unsigned c,int x,int y)const{return tilePix_[(c&255)*64+y*8+x];}
u8 MappyVideo::spritePixel(unsigned c,int x,int y)const{return spritePix_[(c&127)*256+y*16+x];}
void MappyVideo::configure(const std::vector<u8>&t,const std::vector<u8>&s,const std::vector<u8>&p,const std::vector<u8>&c,const std::vector<u8>&sl){
 tilePix_.assign(256*64,0);
 for(unsigned code=0;code<256;++code)for(int y=0;y<8;++y)for(int x=0;x<8;++x){unsigned bit=code*128+y*8+(x<4?64+x:x-4);u8 px=0;for(int pl=0;pl<2;++pl){const unsigned bp=bit+unsigned(pl*4),by=bp>>3,bi=bp&7;if(by<t.size())px|=((t[by]>>(7-bi))&1)<<(1-pl);}tilePix_[code*64+y*8+x]=px;}
 spritePix_.assign(128*256,0);
 for(unsigned code=0;code<128;++code)for(int y=0;y<16;++y)for(int x=0;x<16;++x){unsigned xo=(x/4)*128+(x%4);unsigned yo=(y<8?y*16:512+(y-8)*16);unsigned bit=code*1024+xo+yo;u8 px=0;for(int pl=0;pl<4;++pl){const unsigned bp=bit+unsigned(pl*4),by=bp>>3,bi=bp&7;if(by<s.size())px|=((s[by]>>(7-bi))&1)<<(3-pl);}spritePix_[code*256+y*16+x]=px;}
 const int ohm3[3]={1000,470,220},ohm2[2]={470,220};
 for(int i=0;i<32;++i){const u8 v=i<(int)p.size()?p[i]:0;const int r=weighted(v&7,ohm3,3),g=weighted((v>>3)&7,ohm3,3),b=weighted((v>>6)&3,ohm2,2);rgb_[i]=0xff000000u|(u32(r)<<16)|(u32(g)<<8)|u32(b);}
 for(int i=0;i<256;++i){clut_[i]=i<(int)c.size()?(c[i]&15):0;slut_[i]=i<(int)sl.size()?(sl[i]&15):0;}
 for(int col=0;col<36;++col)for(int row=0;row<60;++row)scanMap_[col*60+row]=u16(scan(col,row)&0x7ff);
 // Pre-map decoded pens through the two PROM lookup tables. This removes the
 // color PROM arithmetic from the per-frame hot path without changing results.
 tileMapped_.resize(64*256*64);
 for(unsigned color=0;color<64;++color)for(unsigned code=0;code<256;++code)for(unsigned pix=0;pix<64;++pix){const u8 pen=tilePix_[code*64+pix];tileMapped_[((color*256+code)*64)+pix]=u8((clut_[(color*4+pen)&255]&15)+16);}
 spriteMapped_.resize(16*128*256);
 for(unsigned color=0;color<16;++color)for(unsigned code=0;code<128;++code)for(unsigned pix=0;pix<256;++pix){const u8 pen=spritePix_[code*256+pix];spriteMapped_[((color*128+code)*256)+pix]=slut_[(color*16+pen)&255]&15;}
 ready_=true;
}
void MappyVideo::drawTiles(const std::array<u8,0x1000>&vram,int scroll,bool priorityPass,bool flip){
 // The 32 center columns scroll vertically. The two columns on each side are
 // fixed. Work one physical column at a time so the expensive tile mapper is
 // reduced from once per pixel to a table lookup once per scanline/column.
 scroll&=0xff;
 for(int col=0;col<36;++col){
  const int x0=col<<3;
  const bool scrolling=col>=2&&col<34;
  for(int sy=0;sy<PhysicalHeight;++sy){
   int wy=scrolling?sy+scroll:sy;
   if(wy>=480)wy-=480;
   const int row=wy>>3;
   const unsigned idx=scanMap_[col*60+row];
   const u8 attr=vram[idx+0x800];
   if(priorityPass && !(attr&0x40))continue;
   const unsigned color=attr&0x3f;
   const unsigned code=vram[idx];
   const u8*src=&tileMapped_[((color*256+code)*64)+((wy&7)<<3)];
   if(!flip){
    u32*dst=&physical_[sy*PhysicalWidth+x0];
    if(!priorityPass){for(int px=0;px<8;++px)dst[px]=rgb_[src[px]];}
    else{for(int px=0;px<8;++px){const u8 indirect=src[px];if(indirect!=31)dst[px]=rgb_[indirect];}}
   }else{
    u32*dst=&physical_[(PhysicalHeight-1-sy)*PhysicalWidth+(PhysicalWidth-1-x0)];
    if(!priorityPass){for(int px=0;px<8;++px)dst[-px]=rgb_[src[px]];}
    else{for(int px=0;px<8;++px){const u8 indirect=src[px];if(indirect!=31)dst[-px]=rgb_[indirect];}}
   }
  }
 }
}
void MappyVideo::drawSprite(const std::array<u8,0x1800>&r,int off,bool flip){
 const int a=0x780+off,b=0xf80+off,c=0x1780+off;
 if((r[c+1]&2)!=0)return;
 int code=r[a];const int color=r[a+1]&15;
 const int sx=int(r[b+1])+256*(r[c+1]&1)-40;
 int sy=256-int(r[b])+1;
 int fx=r[c]&1,fy=(r[c]>>1)&1;const int sizex=(r[c]>>2)&1,sizey=(r[c]>>3)&1;
 if(flip){fx^=1;fy^=1;}
 code&=~sizex;code&=~(sizey<<1);sy-=16*sizey;sy=(sy&255)-32;
 static const int go[2][2]={{0,1},{2,3}};
 for(int yy=0;yy<=sizey;++yy)for(int xx=0;xx<=sizex;++xx){
  const int sc=(code+go[yy^(sizey*fy)][xx^(sizex*fx)])&127;
  const int dx0=sx+(xx<<4),dy0=sy+(yy<<4);
  const u8*base=&spriteMapped_[((color*128+sc)*256)];
  for(int py=0;py<16;++py){const int dy=dy0+py;if((unsigned)dy>=PhysicalHeight)continue;const int qy=fy?15-py:py;u32*dst=&physical_[dy*PhysicalWidth];const u8*src=&base[qy*16];for(int px=0;px<16;++px){const int dx=dx0+px;if((unsigned)dx>=PhysicalWidth)continue;const int qx=fx?15-px:px;const u8 indirect=src[qx];if(indirect!=15)dst[dx]=rgb_[indirect];}}
 }
}
void MappyVideo::rotateToNative(){
 // The arcade monitor is portrait. Board flip state has already been applied
 // per device (tilemap globally, sprite graphics locally) before this fixed
 // monitor rotation.
 for(int fy=0;fy<NativeHeight;++fy){u32*dst=&fb_[fy*NativeWidth];for(int fx=0;fx<NativeWidth;++fx)dst[fx]=physical_[(PhysicalHeight-1-fx)*PhysicalWidth+fy];}
}
void MappyVideo::render(const std::array<u8,0x1000>&vram,const std::array<u8,0x1800>&ram,int scroll,bool flip){if(!ready_)return;drawTiles(vram,scroll,false,flip);for(int o=0;o<0x80;o+=2)drawSprite(ram,o,flip);drawTiles(vram,scroll,true,flip);rotateToNative();}
}
