#pragma once
#include "../core/Types.h"
#include "../rom/PolePositionROM.h"
#include <array>
#include <vector>
namespace board_polepositionii {
class PolePositionVideo {
public:
    static const int NativeWidth=256, NativeHeight=224;
    PolePositionVideo();
    void reset();
    void setROM(const PolePositionROM* rom);
    void setChacl(bool v){chacl_=v;}
    void setScroll(u16 v){scroll_=v;}
    void setRoadVScroll(u16 v){roadVScroll_=v;}
    u16 scroll() const { return scroll_; }
    u16 roadVScroll() const { return roadVScroll_; }
    const std::vector<u32>& framebuffer() const{return framebuffer_;}
    void render(const std::array<u16,0x800>& sprite,const std::array<u16,0x400>& road,
                const std::array<u16,0x400>& alpha,const std::array<u16,0x800>& view);
private:
    void decodeGraphics();
    void decodeRoad();
    static u8 bitAt(const u8* region,std::size_t bytes,std::size_t bitIndex);
    const PolePositionROM* rom_; bool chacl_;u16 scroll_,roadVScroll_;
    std::array<u32,128> palette_;std::array<u16,256> vertical_;
    std::array<u32,128*4> alphaLut_;
    std::array<u32,64*4> bgLut_;
    std::array<u32,128*16> spriteLut_;
    std::array<u32,16*64> roadLut_;
    std::array<u8,512*64> decodedChars_,decodedTiles_;
    std::array<u8,128*256> decodedSmallSprites_;
    std::array<u8,128*1024> decodedBigSprites_;
    // Road ROM output before palette lookup: 128 scanline phases x 64
    // eight-pixel chunks x 8 pixels. This is immutable ROM logic, so decode
    // it once instead of re-running the bit/carry network every frame.
    std::array<u8,128*64*8> decodedRoad_;
    std::vector<u32> framebuffer_;
};
}
