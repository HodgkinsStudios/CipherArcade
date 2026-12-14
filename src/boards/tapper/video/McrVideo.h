#pragma once
#include "../core/Types.h"
#include <array>
#include <cstddef>
#include <vector>
namespace board_tapper {
class McrVideo {
public:
    static const int NativeWidth=512, NativeHeight=480;
    McrVideo();
    void reset(bool cold=true);
    void setBackgroundROM(const std::vector<u8>& r);
    void setSpriteROM(const std::vector<u8>& r);
    void paletteWrite(u8 offset,u8 value);
    void render(const std::array<u8,0x800>& vram,const std::array<u8,0x200>& spr,bool flip);
    const std::vector<u32>& framebuffer() const{return fb_;}
private:
    std::vector<u8> bgrom_,srom_,bgpix_,spix_;
    std::array<u8,0x80> palram_{};
    std::array<u32,64> palette_{};
    std::vector<u32> fb_;
    std::vector<u8> pri_;
    void decodeBg(); void decodeSprites();
    static u8 bit(const std::vector<u8>& r,std::size_t b);
    static u8 pal3(u8 v){return (u8)((v<<5)|(v<<2)|(v>>1));}
};
}
