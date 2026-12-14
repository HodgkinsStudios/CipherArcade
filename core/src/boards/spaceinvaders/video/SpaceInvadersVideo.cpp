#include "SpaceInvadersVideo.h"
#include <algorithm>
namespace invemu {
namespace {
inline u32 cabinetOverlayPen(int x,int y){
    // MAME's invaders.lay reproduces the original cellophane strip overlay.
    // Bounds are in the final 224x260 portrait presentation and are applied
    // after any monitor flip, just like a physical overlay fixed to the screen.
    if(y>=32 && y<62) return 0xff2020u;
    if(y>=184 && y<240) return 0x20ff20u;
    if(y>=240 && y<260 && x>=16 && x<134) return 0x20ff20u;
    return 0xffffffu;
}
}
SpaceInvadersVideo::SpaceInvadersVideo():framebuffer_(NativeWidth*NativeHeight,0){ }
void SpaceInvadersVideo::reset(){ std::fill(framebuffer_.begin(),framebuffer_.end(),0); }
void SpaceInvadersVideo::render(const std::array<u8,0x6000>& m,bool flip){
    const u32 black=0x000000u;
    std::fill(framebuffer_.begin(),framebuffer_.end(),black);

    // The Midway scan chain begins each 260-pixel line with four blank pixels,
    // loads video RAM every eight pixels beginning at raster x=4, and flushes
    // the final four bits after x=255.  After the cabinet's ROT270 presentation,
    // this is a 224x260 picture: 256 data rows plus four blank rows.  Mapping a
    // VRAM bit at dataX 0..255 to y=255-dataX is algebraically identical to the
    // hardware x=(dataX+4) then ROT270 transform; y=256..259 remain the initial
    // four blank raster pixels.
    for(unsigned off=0;off<0x1c00;++off){
        const u8 bits=m[0x2400+off];
        const int dataX=int((off&31u)*8u);
        const int rawY=int(off>>5);
        for(int b=0;b<8;++b){
            if(!(bits&(1u<<b))) continue;
            int x=rawY;
            int y=255-(dataX+b);
            if(flip){
                x=NativeWidth-1-x;
                y=NativeHeight-1-y;
            }
            if((unsigned)x<(unsigned)NativeWidth && (unsigned)y<(unsigned)NativeHeight)
                framebuffer_[std::size_t(y)*NativeWidth+x]=cabinetOverlayPen(x,y);
        }
    }
}
}
