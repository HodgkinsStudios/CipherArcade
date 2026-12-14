// Created by Jacob Hodgkins
#include "SuperPacVideo.h"
#include <algorithm>
namespace board_pacpal {
namespace {static int weighted(int bits,const int*ohm,int n){double sum=0,max=0;for(int i=0;i<n;++i){const double w=1.0/ohm[i];max+=w;if(bits&(1<<i))sum+=w;}return int(sum/max*255.0+0.5);}}
SuperPacVideo::SuperPacVideo():fb_(NativeWidth*NativeHeight,0xff000000u),ready_(false),backgroundValid_(false),backgroundFlip_(false){physical_.fill(0xff000000u);background_.fill(0xff000000u);spritePlane_.fill(15);backgroundVram_.fill(0);spriteTouched_.reserve(8192);priorityPixels_.reserve(16384);rgb_.fill(0xff000000u);clut_.fill(0);slut_.fill(0);scanMap_.fill(0);}
void SuperPacVideo::reset(){std::fill(fb_.begin(),fb_.end(),0xff000000u);physical_.fill(0xff000000u);background_.fill(0xff000000u);spritePlane_.fill(15);spriteTouched_.clear();priorityPixels_.clear();backgroundValid_=false;}
int SuperPacVideo::scan(int col,int row)const{row+=2;col-=2;if(col&0x20)return row+((col&0x1f)<<5);return col+(row<<5);}
void SuperPacVideo::configure(const std::vector<u8>&t,const std::vector<u8>&s,const std::vector<u8>&p,const std::vector<u8>&c,const std::vector<u8>&sl){
 tilePix_.assign(256*64,0);
 // MAME charlayout: two packed planes at bit offsets 0/4, X offsets 64..67 then 0..3.
 for(unsigned code=0;code<256;++code)for(int y=0;y<8;++y)for(int x=0;x<8;++x){const unsigned bit=code*128+y*8+(x<4?64u+unsigned(x):unsigned(x-4));u8 px=0;for(int pl=0;pl<2;++pl){const unsigned bp=bit+unsigned(pl*4),by=bp>>3,bi=bp&7;if(by<t.size())px|=u8(((t[by]>>(7-bi))&1)<<(1-pl));}tilePix_[code*64+y*8+x]=px;}
 spritePix_.assign(128*256,0);
 // MAME Super Pac-Man 16x16 2-bpp layout: four 4-pixel groups across, two 8-line groups down.
 for(unsigned code=0;code<128;++code)for(int y=0;y<16;++y)for(int x=0;x<16;++x){
  const unsigned xo=unsigned((x/4)*64+(x&3));const unsigned yo=unsigned(y<8?y*8:256+(y-8)*8);const unsigned bit=code*512+xo+yo;u8 px=0;
  for(int pl=0;pl<2;++pl){const unsigned bp=bit+unsigned(pl*4),by=bp>>3,bi=bp&7;if(by<s.size())px|=u8(((s[by]>>(7-bi))&1)<<(1-pl));}
  spritePix_[code*256+y*16+x]=px;
 }
 const int ohm3[3]={1000,470,220},ohm2[2]={470,220};
 for(int i=0;i<32;++i){const u8 v=i<(int)p.size()?p[i]:0;const int r=weighted(v&7,ohm3,3),g=weighted((v>>3)&7,ohm3,3),b=weighted((v>>6)&3,ohm2,2);rgb_[i]=0xff000000u|(u32(r)<<16)|(u32(g)<<8)|u32(b);}
 for(int i=0;i<256;++i){clut_[i]=i<(int)c.size()?u8(c[i]&15):0;slut_[i]=i<(int)sl.size()?u8(sl[i]&15):0;}
 for(int col=0;col<36;++col)for(int row=0;row<28;++row)scanMap_[col*28+row]=u16(scan(col,row)&0x3ff);
 tileMapped_.resize(64*256*64);
 for(unsigned color=0;color<64;++color)for(unsigned code=0;code<256;++code)for(unsigned pix=0;pix<64;++pix){const u8 pen=tilePix_[code*64+pix];tileMapped_[((color*256+code)*64)+pix]=u8((clut_[(color*4+pen)&255]^15)+16);}
 spriteMapped_.resize(64*128*256);
 for(unsigned color=0;color<64;++color)for(unsigned code=0;code<128;++code)for(unsigned pix=0;pix<256;++pix){const u8 pen=spritePix_[code*256+pix];spriteMapped_[((color*128+code)*256)+pix]=slut_[(color*4+pen)&255]&15;}
 backgroundValid_=false;
 ready_=true;
}
void SuperPacVideo::drawTiles(const std::array<u8,0x800>&vram,bool priorityPass,bool flip){
 for(int col=0;col<36;++col)for(int row=0;row<28;++row){
  const unsigned idx=scanMap_[col*28+row];const u8 attr=vram[idx+0x400];if(priorityPass&&!(attr&0x40))continue;const unsigned color=attr&0x3f,code=vram[idx];const u8*base=&tileMapped_[((color*256+code)*64)];
  for(int py=0;py<8;++py){for(int px=0;px<8;++px){const u8 indirect=base[py*8+px];if(priorityPass&&indirect==31)continue;int dx=col*8+px,dy=row*8+py;if(flip){dx=PhysicalWidth-1-dx;dy=PhysicalHeight-1-dy;}physical_[dy*PhysicalWidth+dx]=rgb_[indirect];}}
 }
}
void SuperPacVideo::rebuildPriorityOverlay(const std::array<u8,0x800>&vram,bool flip){
 priorityPixels_.clear();
 for(int col=0;col<36;++col)for(int row=0;row<28;++row){
  const unsigned idx=scanMap_[col*28+row];const u8 attr=vram[idx+0x400];if(!(attr&0x40))continue;
  const unsigned color=attr&0x3f,code=vram[idx];const u8*base=&tileMapped_[((color*256+code)*64)];
  for(int py=0;py<8;++py)for(int px=0;px<8;++px){const u8 indirect=base[py*8+px];if(indirect==31)continue;int dx=col*8+px,dy=row*8+py;if(flip){dx=PhysicalWidth-1-dx;dy=PhysicalHeight-1-dy;}PriorityPixel pp={unsigned(dy*PhysicalWidth+dx),rgb_[indirect]};priorityPixels_.push_back(pp);}
 }
}
void SuperPacVideo::applyPriorityOverlay(){for(std::size_t n=0;n<priorityPixels_.size();++n)physical_[priorityPixels_[n].index]=priorityPixels_[n].color;}
void SuperPacVideo::drawSpritePlane(const std::array<u8,0x1800>&r,int off,bool flip){
 const int a=0x780+off,b=0xf80+off,c=0x1780+off;if((r[c+1]&2)!=0)return;
 int code=r[a];const int color=r[a+1]&0x3f;const int sx=int(r[b+1])+256*(r[c+1]&1)-40;int sy=256-int(r[b])+1;int fx=r[c]&1,fy=(r[c]>>1)&1;const int sizex=(r[c]>>2)&1,sizey=(r[c]>>3)&1;
 if(flip){fx^=1;fy^=1;}code&=~sizex;code&=~(sizey<<1);sy-=16*sizey;sy=(sy&255)-32;static const int go[2][2]={{0,1},{2,3}};
 for(int yy=0;yy<=sizey;++yy)for(int xx=0;xx<=sizex;++xx){const int sc=(code+go[yy^(sizey*fy)][xx^(sizex*fx)])&127;const int dx0=sx+(xx<<4),dy0=sy+(yy<<4);const u8*base=&spriteMapped_[((color*128+sc)*256)];for(int py=0;py<16;++py){const int dy=dy0+py;if((unsigned)dy>=PhysicalHeight)continue;const int qy=fy?15-py:py;u8*dst=&spritePlane_[dy*PhysicalWidth];const u8*src=&base[qy*16];for(int px=0;px<16;++px){const int dx=dx0+px;if((unsigned)dx>=PhysicalWidth)continue;const int qx=fx?15-px:px;const u8 indirect=src[qx];if(indirect!=15){const unsigned pi=unsigned(dy*PhysicalWidth+dx);if(dst[dx]==15)spriteTouched_.push_back(pi);dst[dx]=indirect;}}}}
}
void SuperPacVideo::composeSprites(bool superOnly){for(std::size_t n=0;n<spriteTouched_.size();++n){const unsigned i=spriteTouched_[n];const u8 p=spritePlane_[i];if(superOnly){if(p==0||p==1)physical_[i]=rgb_[p];}else physical_[i]=rgb_[p];}}
void SuperPacVideo::rotateToNative(){for(int fy=0;fy<NativeHeight;++fy){u32*dst=&fb_[fy*NativeWidth];for(int fx=0;fx<NativeWidth;++fx)dst[fx]=physical_[(PhysicalHeight-1-fx)*PhysicalWidth+fy];}}
void SuperPacVideo::render(const std::array<u8,0x800>&vram,const std::array<u8,0x1800>&ram,bool flip){if(!ready_)return;
 const bool rebuildBackground=!backgroundValid_||backgroundFlip_!=flip||backgroundVram_!=vram;
 if(rebuildBackground){drawTiles(vram,false,flip);background_=physical_;rebuildPriorityOverlay(vram,flip);backgroundVram_=vram;backgroundFlip_=flip;backgroundValid_=true;}
 else physical_=background_;
 for(std::size_t n=0;n<spriteTouched_.size();++n)spritePlane_[spriteTouched_[n]]=15;
 spriteTouched_.clear();
 for(int o=0;o<0x80;o+=2)drawSpritePlane(ram,o,flip);
 composeSprites(false);applyPriorityOverlay();composeSprites(true);rotateToNative();}
}
