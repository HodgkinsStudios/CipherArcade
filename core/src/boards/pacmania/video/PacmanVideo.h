#pragma once
#include "../core/Types.h"
#include <array>
#include <vector>

namespace board_pacmania {

class PacmanVideo {
public:
    // Namco System 1 raw visible area is 288x224; Pac-Mania (World) is ROT270.
    // The retained frontend therefore remains 224x288, exactly like Pac-Man.
    static const int RawWidth = 288;
    static const int RawHeight = 224;
    static const int NativeWidth = 224;
    static const int NativeHeight = 288;

    PacmanVideo();
    void reset();
    void setROMs(const std::vector<u8>& chars, const std::vector<u8>& mask, const std::vector<u8>& sprites);
    void render(const std::array<u8,0x8000>& videoRam,
                const std::array<u8,0x20>& control,
                const std::array<u8,0x800>& spriteRam,
                const std::array<u8,0x2000>& palR,
                const std::array<u8,0x2000>& palG,
                const std::array<u8,0x2000>& palB,
                const std::array<u16,8>& c116Regs,
                bool flipScreen);

    const std::vector<u32>& framebuffer() const { return framebuffer_; }
    const std::vector<u32>& rawFramebuffer() const { return raw_; }

private:
    u8 tilePixel(u16 code,int x,int y) const;
    bool tileOpaque(u16 code,int x,int y) const;
    u8 spritePixel(u16 code,int x,int y) const;
    u32 pen(int index,const std::array<u8,0x2000>& r,const std::array<u8,0x2000>& g,const std::array<u8,0x2000>& b) const;

    const std::vector<u8>* chars_;
    const std::vector<u8>* mask_;
    const std::vector<u8>* sprites_;
    std::vector<u32> raw_;
    std::vector<u32> framebuffer_;
    std::vector<u16> pen_buffer_;
    std::vector<u8> priority_;
};
}
