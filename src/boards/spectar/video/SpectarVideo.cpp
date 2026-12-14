#include "SpectarVideo.h"
#include "../core/SpectarBus.h"
#include <algorithm>

namespace board_spectar {
namespace {
u32 penColor(const std::array<u8,3>& latch, int which) {
    const u8 r = ((latch[2] >> which) & 1) ? 255 : 0;
    const u8 g = ((latch[1] >> which) & 1) ? 255 : 0;
    const u8 b = ((latch[0] >> which) & 1) ? 255 : 0;
    return 0xff000000u | (static_cast<u32>(r)<<16) | (static_cast<u32>(g)<<8) | b;
}
}

SpectarVideo::SpectarVideo() : framebuffer_(NativeWidth*NativeHeight, 0xff000000u) {}
void SpectarVideo::reset() { std::fill(framebuffer_.begin(), framebuffer_.end(), 0xff000000u); }

std::array<u32,8> SpectarVideo::decodePalette(const std::array<u8,3>& latch) {
    std::array<u32,8> pens;
    pens[0]=penColor(latch,0); pens[1]=penColor(latch,7);
    pens[2]=penColor(latch,0); pens[3]=penColor(latch,6);
    pens[4]=penColor(latch,4); pens[5]=penColor(latch,3);
    pens[6]=penColor(latch,2); pens[7]=penColor(latch,1);
    return pens;
}

void SpectarVideo::drawSprite(const SpectarBus& bus, int code, int sx, int sy, u32 color, bool clampY) {
    if (clampY && sy < 0) sy=0;
    const std::array<u8,0x400>& gfx = bus.spriteRom();
    code &= 31; // 0x400 bytes / 32 bytes per sprite
    const int base = code * 32;
    for (int y=0;y<16;++y) {
        const int dy=sy+y; if (dy<0 || dy>=NativeHeight) continue;
        const u8 left=gfx[base+y], right=gfx[base+16+y];
        for (int x=0;x<16;++x) {
            const int dx=sx+x; if (dx<0 || dx>=NativeWidth) continue;
            const u8 byte = x<8 ? left : right;
            const int bit = 7-(x&7);
            if (byte & (1u<<bit)) framebuffer_[dy*NativeWidth+dx]=color;
        }
    }
}

void SpectarVideo::render(const SpectarBus& bus) {
    const std::array<u8,3>& l=bus.colorLatch();
    const std::array<u32,8> pens=decodePalette(l);
    const u32 off=pens[0]; // MAME uses palette pen 0 as the character off-pen
    const std::array<u8,0x400>& vr=bus.videoRam();
    const std::array<u8,0x800>& cr=bus.charRam();
    for (int offs=0;offs<0x400;++offs) {
        const int cy0=(offs>>5)*8, cx0=(offs&31)*8;
        const u8 code=vr[offs];
        const u32 on=pens[4+((code>>6)&3)];
        for (int y=0;y<8;++y) {
            u8 bits=cr[(static_cast<int>(code)<<3)|y];
            for (int x=0;x<8;++x)
                framebuffer_[(cy0+y)*NativeWidth+cx0+x]=(bits&(0x80>>x))?on:off;
        }
    }
    const int set2=(bus.spriteEnable()&0x40)?1:0;
    drawSprite(bus, ((bus.spriteNumber()>>4)&0x0f)+32+16*set2,
               232-static_cast<int>(bus.sprite2X()), 240-static_cast<int>(bus.sprite2Y()), pens[3], false);
    // On this early Spectar configuration MAME's collision mask is zero, which
    // also makes motion object 1 unconditionally enabled.
    const int set1=(bus.spriteEnable()&0x20)?1:0;
    drawSprite(bus, (bus.spriteNumber()&0x0f)+16*set1,
               232-static_cast<int>(bus.sprite1X()), 240-static_cast<int>(bus.sprite1Y()), pens[1], true);
}

} // namespace board_spectar
