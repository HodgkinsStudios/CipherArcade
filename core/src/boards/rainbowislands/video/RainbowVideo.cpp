#include "RainbowVideo.h"
#include "../core/Bus.h"
#include <algorithm>

namespace board_rainbowislands {
namespace {
inline u16 be16(const std::array<u8,0x10000>& r,int o){return (u16(r[o])<<8)|r[o+1];}
inline u16 be16s(const std::array<u8,0x4000>& r,int o){return (u16(r[o])<<8)|r[o+1];}
}

RainbowVideo::RainbowVideo(){reset();}
void RainbowVideo::reset(){
 framebuffer_.assign(NativeWidth*NativeHeight,0xff000000u);
 paletteCache_.fill(0xff000000u);
}

void RainbowVideo::setGraphicsROM(const std::vector<u8>&t,const std::vector<u8>&s){tiles_=t;sprites_=s;decode();}

void RainbowVideo::decode(){
 // Taito PC080SN 8x8 packed 4bpp layout. MAME gfx_layout plane 0 is
 // the most-significant output pen bit here; preserving that significance is
 // essential because reversing it keeps shapes intact but selects wrong colors.
 decTiles_.assign((tiles_.size()/32)*64,0);
 static const int txo[8]={8,12,0,4,24,28,16,20};
 for(std::size_t c=0;c<tiles_.size()/32;c++)
  for(int y=0;y<8;y++)for(int x=0;x<8;x++){
   const int bit=y*32+txo[x]; u8 p=0;
   for(int b=0;b<4;b++)p|=((tiles_[c*32+(bit+b)/8]>>(7-((bit+b)&7)))&1)<<(3-b);
   decTiles_[c*64+y*8+x]=p;
  }

 // Taito PC090OJ 16x16 packed 4bpp layout; same MSB-first pen significance.
 decSprites_.assign((sprites_.size()/128)*256,0);
 static const int sxo[16]={8,12,0,4,24,28,16,20,40,44,32,36,56,60,48,52};
 for(std::size_t c=0;c<sprites_.size()/128;c++)
  for(int y=0;y<16;y++)for(int x=0;x<16;x++){
   const int bit=y*64+sxo[x]; u8 p=0;
   for(int b=0;b<4;b++)p|=((sprites_[c*128+(bit+b)/8]>>(7-((bit+b)&7)))&1)<<(3-b);
   decSprites_[c*256+y*16+x]=p;
  }
}

void RainbowVideo::rebuildPalette(const Bus& b){
 // Hardware palette is xBBBBBGGGGGRRRRR. Expand each 5-bit DAC value by
 // bit replication, not by a gamma/brightness approximation.
 const auto& p=b.paletteRam();
 for(int pen=0;pen<2048;pen++){
  const int o=pen*2; const u16 v=(u16(p[o])<<8)|p[o+1];
  int r=v&31,g=(v>>5)&31,bl=(v>>10)&31;
  r=(r<<3)|(r>>2); g=(g<<3)|(g>>2); bl=(bl<<3)|(bl>>2);
  paletteCache_[pen]=0xff000000u|(u32(r)<<16)|(u32(g)<<8)|u32(bl);
 }
}

void RainbowVideo::drawLayer(const Bus& b,int layer,bool opaque){
 const auto&r=b.tileRam();
 const int base=layer?0x8000:0;
 const int rowBase=layer?0xc000:0x4000;
 const int scrollX=b.scrollX(layer), scrollY=b.scrollY(layer);
 const bool globalFlip=(b.tileCtrl()&1)!=0;

 for(int sy=0;sy<NativeHeight;sy++){
  // The board has a 256-line raster and exposes lines 16..239. PC080SN
  // rowscroll is indexed by the *screen scanline* before Y scroll is applied;
  // MAME achieves the same relationship by rotating the row-scroll indices by
  // scrolly when programming the tilemap rows.
  const int screenY=sy+16;
  const int drawY=globalFlip?(255-screenY):screenY;
  const int mapY=(drawY+scrollY)&0x1ff;
  const s16 rowScroll=(s16)be16(r,rowBase+((drawY&0xff)*2));
  u32* dst=&framebuffer_[(std::size_t)sy*NativeWidth];

  for(int sx=0;sx<NativeWidth;sx++){
   const int drawX=globalFlip?(319-sx):sx;
   const int mapX=(drawX+scrollX-rowScroll+16)&0x1ff;
   const int ti=(mapY>>3)*64+(mapX>>3);
   const int o=base+ti*4;
   const u16 attr=be16(r,o), codew=be16(r,o+2);
   int x=mapX&7,y=mapY&7;
   // mapX/mapY are already transformed back into the original 512x512
   // tilemap coordinate space when globalFlip is active. Reversing the
   // per-tile flags here would apply the global flip a second time.
   bool fx=(attr&0x4000)!=0, fy=(attr&0x8000)!=0;
   if(fx)x=7-x;
   if(fy)y=7-y;
   const u8 px=tilePixel(codew&0x3fff,x,y);
   // PC080SN exposes a 9-bit color field, while this board connects a
   // 2048-entry palette (128 16-pen banks). Hardware/GFX decode therefore
   // aliases the upper selector bits; masking to 0x7f is the exact effective
   // palette bank on Rainbow Islands.
   if(opaque||px)dst[sx]=color(((attr&0x7f)<<4)|px);
  }
 }
}

void RainbowVideo::drawSprites(const Bus& b){
 const auto&r=b.spriteRam();
 // PC090OJ object 0 has highest priority, so walk backward and paint object 0
 // last. Only the first 0x800 bytes (256 objects x 8 bytes) are active.
 for(int n=255;n>=0;n--){
  const int o=n*8;
  const u16 w0=be16s(r,o),wy=be16s(r,o+2),wc=be16s(r,o+4),wx=be16s(r,o+6);
  const int code=wc&0x1fff;
  const int col=(w0&15)|((b.spritePaletteBank()&15)<<4);
  int x=wx&0x1ff,y=wy&0x1ff;
  bool fx=(w0&0x4000)!=0,fy=(w0&0x8000)!=0;
  if(x>0x140)x-=0x200;
  if(y>0x140)y-=0x200;

  // PC090OJ control lives at word offset 0xdff. Rainbow Islands runs the
  // controller in the active-low orientation when bit 0 is clear.
  const u16 ctrl=be16s(r,0x1bfe);
  if(!(ctrl&1)){x=320-x-16;y=256-y-16;fx=!fx;fy=!fy;}

  for(int py=0;py<16;py++){
   const int sy=y+py-16; if((unsigned)sy>=(unsigned)NativeHeight)continue;
   u32* dst=&framebuffer_[(std::size_t)sy*NativeWidth];
   const int ty=fy?15-py:py;
   const u8* src=(code>=0 && (std::size_t)code*256<decSprites_.size())?&decSprites_[(std::size_t)code*256+ty*16]:0;
   if(!src)continue;
   for(int px=0;px<16;px++){
    const int sx=x+px; if((unsigned)sx>=(unsigned)NativeWidth)continue;
    const u8 p=src[fx?15-px:px]; if(p)dst[sx]=color((col<<4)|p);
   }
  }
 }
}

void RainbowVideo::render(const Bus&b){
 if(framebuffer_.size()!=NativeWidth*NativeHeight)reset();
 rebuildPalette(b);
 // Rainbow Islands fixed priority: BG opaque, sprites, then transparent FG.
 drawLayer(b,0,true); drawSprites(b); drawLayer(b,1,false);
}
}
