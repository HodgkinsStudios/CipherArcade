// Created by Jacob Hodgkins
#include "DonkeyKong3Video.h"
#include <algorithm>
namespace board_donkeykong3 { namespace {
struct RGB {int r,g,b;}; static int cl8(int v){return v<0?0:v>255?255:v;}
static int net4(int in){
 const double V=5.0,VOL=.05,rb=470.0,R[4]={2200.0,1000.0,470.0,220.0}; double g=1.0/rb,w=V/rb;
 for(int b=0;b<4;b++) if(((in>>b)&1)==0){g+=1.0/R[b];w+=VOL/R[b];}
 double v=w/g; v=std::max(.7,v); v=V-v; v=std::max(0.0,v-.7); v=std::min(v,V-1.4); v=v/(V-1.4)*V; return cl8((int)(v*255.0/V+.4));
}
static void normalize(std::array<RGB,256>& a){int ymin=255000,ymax=0;for(auto&c:a){int y=299*c.r+587*c.g+114*c.b;ymin=std::min(ymin,y);ymax=std::max(ymax,y);}if(ymax==ymin)return;for(auto&c:a){int y=299*c.r+587*c.g+114*c.b;int u=(c.b-y/1000)*492/1000,v=(c.r-y/1000)*877/1000;int t=((y-ymin)*256)/(ymax-ymin);c.r=cl8(t+1140*v/1000);c.g=cl8(t-395*u/1000-581*v/1000);c.b=cl8(t+2032*u/1000);}}
}
DonkeyKong3Video::DonkeyKong3Video():rom_(0),framebuffer_(NativeWidth*NativeHeight,0xff000000u){palette_.fill(0xff000000u);chars_.fill(0);sprites_.fill(0);tile_color_code_.fill(0);}
void DonkeyKong3Video::reset(){std::fill(framebuffer_.begin(),framebuffer_.end(),0xff000000u);}
void DonkeyKong3Video::installRom(const EmbeddedDonkeyKong3RomSet*r){rom_=r;buildPalette();buildGraphicsCache();reset();}
void DonkeyKong3Video::buildPalette(){if(!rom_){palette_.fill(0xff000000u);return;}std::array<RGB,256>a;for(int i=0;i<256;i++){u8 p=rom_->proms[i],q=rom_->proms[0x200+i];a[i]={net4((p>>4)&15),net4(p&15),net4(q&15)};}normalize(a);for(int i=0;i<256;i++)palette_[i]=0xff000000u|(u32(a[i].r)<<16)|(u32(a[i].g)<<8)|u32(a[i].b);}
void DonkeyKong3Video::buildGraphicsCache(){chars_.fill(0);sprites_.fill(0);tile_color_code_.fill(0);if(!rom_)return;
 for(int c=0;c<512;c++)for(int y=0;y<8;y++){size_t o=c*8+y;u8 msb=rom_->chars[0x1000+o],lsb=rom_->chars[o];for(int x=0;x<8;x++){int bit=7-x;chars_[c*64+y*8+x]=u8((((msb>>bit)&1)<<1)|((lsb>>bit)&1));}}
 for(int c=0;c<256;c++)for(int y=0;y<16;y++)for(int x=0;x<16;x++){int half=x>=8,bit=7-(x&7);size_t o=c*16+y+(half?0x1000:0);u8 msb=rom_->sprites[0x2000+o],lsb=rom_->sprites[o];sprites_[c*256+y*16+x]=u8((((msb>>bit)&1)<<1)|((lsb>>bit)&1));}
 for(int i=0;i<0x400;i++)tile_color_code_[i]=rom_->proms[0x400+(i%32)+32*((i/32)/4)]&15;
}
u8 DonkeyKong3Video::decodedCharPixel(int c,int x,int y)const{return(c>=0&&c<512&&x>=0&&x<8&&y>=0&&y<8)?chars_[c*64+y*8+x]:0;}
u8 DonkeyKong3Video::decodedSpritePixel(int c,int x,int y)const{return(c>=0&&c<256&&x>=0&&x<16&&y>=0&&y<16)?sprites_[c*256+y*16+x]:0;}
void DonkeyKong3Video::renderScanline(int raw,const std::array<u8,0x400>&vr,const std::array<u8,0x400>&sr,int pal,int sb,int gb,bool flip){if(!rom_||raw<0||raw>255)return;std::array<u8,256> line;
 for(int rx=0;rx<256;rx++){int sx=flip?255-rx:rx,sy=flip?255-raw:raw,idx=(sy>>3)*32+(sx>>3),color=tile_color_code_[idx]+16*(pal&3),code=vr[idx]+256*(gb&1),pen=decodedCharPixel(code,sx&7,sy&7);line[rx]=u8((color*4+pen)&255);}
 int sv=(raw-1)&255,svc=sv,ay=flip?0xf7:0xf9,ax=0xf7;if(flip){sv^=255;svc^=255;}int base=(sb&1)<<9,sel=0;
 for(int off=base;sel<16&&off<base+0x200;off+=4){int y=sr[off&0x3ff];if(((y+ay+1+sv)&0xf0)!=0xf0)continue;u8 attr=sr[(off+2)&0x3ff];int code=(sr[(off+1)&0x3ff]&0x7f)+((attr&0x40)<<1),color=(attr&15)+16*(pal&3);bool fx=attr&0x80,fy=sr[(off+1)&0x3ff]&0x80;int x=(sr[(off+3)&0x3ff]+ax+1)&255;if(flip){x=(x^255)-15;fx=!fx;}y=raw-((y+ay+1+svc)&15);int py=raw-y,sy=fy?15-py:py;for(int px=0;px<16;px++){u8 pen=decodedSpritePixel(code,fx?15-px:px,sy);if(pen){int dx=(x+px)&255;line[dx]=u8((color*4+pen)&255);}}sel++;}
 if(raw>=16&&raw<=239){int dx=raw-16;for(int rx=0;rx<256;rx++)framebuffer_[(255-rx)*NativeWidth+dx]=palette_[line[rx]];}
}
void DonkeyKong3Video::render(const std::array<u8,0x400>&v,const std::array<u8,0x400>&s,int p,int b,int g,bool f){for(int l=0;l<256;l++)renderScanline(l,v,s,p,b,g,f);}
}
