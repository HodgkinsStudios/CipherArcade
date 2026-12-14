#include "MissileVideo.h"
#include <algorithm>

namespace board_missilecommand {

MissileVideo::MissileVideo() : vram_(0x4000,0), framebuffer_(NativeWidth*NativeHeight,0) { reset(); }
void MissileVideo::reset() {
    std::fill(vram_.begin(),vram_.end(),0);
    std::fill(framebuffer_.begin(),framebuffer_.end(),0);
    palette_raw_.fill(0);
    for(int i=0;i<8;++i) palette_[i]=0;
}

u16 MissileVideo::bit3Address(u16 a) {
    return static_cast<u16>((( a & 0x0800) >> 1) |
                            ((~a & 0x0800) >> 2) |
                            (( a & 0x07f8) >> 2) |
                            (( a & 0x1000) >> 12));
}

void MissileVideo::writePalette(u8 index,u8 data) {
    palette_raw_[index&7]=data;
    const u8 r=(data&0x08)?0:255;
    const u8 g=(data&0x04)?0:255;
    const u8 b=(data&0x02)?0:255;
    palette_[index&7]=(static_cast<u32>(r)<<16)|(static_cast<u32>(g)<<8)|b;
}

void MissileVideo::renderScanline(int v,bool flipped) {
    if(v<MissileTiming::VisibleTop || v>=MissileTiming::VerticalTotal) return;
    const int outY=v-MissileTiming::VisibleTop;
    if(outY<0||outY>=NativeHeight) return;

    const int effy=flipped?((256+24-v)&0xff):v;
    const u8* const src=&vram_[static_cast<std::size_t>(effy)*64];
    const u8* const src3=(effy>=224)
        ? &vram_[bit3Address(static_cast<u16>(effy<<8))]
        : 0;
    u32* const dst=&framebuffer_[static_cast<std::size_t>(outY)*NativeWidth];

    // Four horizontal pixels are packed into each VRAM byte.  Walking by byte
    // avoids divisions in the hot raster path while preserving the exact MAME/
    // schematic bit selection: source bits 0..3 become pixel bit 1, and source
    // bits 4..7 become pixel bit 2.  The lower region ORs in the scattered
    // third bit from every other byte of the auxiliary bitplane.
    if(!src3) {
        for(int group=0; group<64; ++group) {
            const u8 b=src[group];
            const int x=group<<2;
            dst[x+0]=palette_[((b&0x01)?2:0)|((b&0x10)?4:0)];
            dst[x+1]=palette_[((b&0x02)?2:0)|((b&0x20)?4:0)];
            dst[x+2]=palette_[((b&0x04)?2:0)|((b&0x40)?4:0)];
            dst[x+3]=palette_[((b&0x08)?2:0)|((b&0x80)?4:0)];
        }
    } else {
        for(int group=0; group<64; ++group) {
            const u8 b=src[group];
            const u8 b3=src3[group&~1];
            const int shift=(group&1)<<2;
            const int x=group<<2;
            dst[x+0]=palette_[((b&0x01)?2:0)|((b&0x10)?4:0)|((b3>>(shift+0))&1)];
            dst[x+1]=palette_[((b&0x02)?2:0)|((b&0x20)?4:0)|((b3>>(shift+1))&1)];
            dst[x+2]=palette_[((b&0x04)?2:0)|((b&0x40)?4:0)|((b3>>(shift+2))&1)];
            dst[x+3]=palette_[((b&0x08)?2:0)|((b&0x80)?4:0)|((b3>>(shift+3))&1)];
        }
    }
}

void MissileVideo::renderWholeFrame(bool flipped) {
    for(int v=MissileTiming::VisibleTop;v<MissileTiming::VerticalTotal;++v) renderScanline(v,flipped);
}

} // namespace board_missilecommand
