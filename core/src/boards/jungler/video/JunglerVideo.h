#pragma once
// Created by Jacob Hodgkins
#include <array>
#include <cstdint>
#include <vector>

class JunglerVideo {
public:
    static constexpr int WIDTH=288;
    static constexpr int HEIGHT=224;
    void load(const std::uint8_t* gfx1,std::size_t gfx1_size,const std::uint8_t* dots,std::size_t dots_size,
              const std::uint8_t* palette_prom,std::size_t palette_size,const std::uint8_t* lookup,std::size_t lookup_size);
    void render(const std::uint8_t* vram,const std::uint8_t* radarattr,std::uint8_t scrollx,std::uint8_t scrolly,
                bool flip,bool stars_enable,std::vector<std::uint32_t>& out_rgb);
    const std::array<std::uint32_t,96>& paletteColors() const { return colors_; }
private:
    std::vector<std::uint8_t> gfx_,dots_;
    std::array<std::uint8_t,256> lookup_{};
    std::array<std::uint32_t,96> colors_{};
    std::array<std::uint8_t,256*8*8> chars_{};
    std::array<std::uint8_t,64*16*16> sprites_{};
    std::array<std::uint8_t,8*4*4> dots_decoded_{};
    std::vector<std::uint8_t> indexed_;
    struct Star{int x,y,c;}; std::vector<Star> stars_;
    static int bit(const std::vector<std::uint8_t>& src,int bitoff);
    int charPixel(int code,int x,int y) const { return chars_[std::size_t(code&0xff)*64+std::size_t(y&7)*8+(x&7)]; }
    int spritePixel(int code,int x,int y) const { return sprites_[std::size_t(code&0x3f)*256+std::size_t(y&15)*16+(x&15)]; }
    int dotPixel(int code,int x,int y) const { return dots_decoded_[std::size_t(code&7)*16+std::size_t(y&3)*4+(x&3)]; }
    void decodeGraphics();
    void buildPalette(const std::uint8_t* prom,std::size_t n);
    void buildStars();
    void drawTileRegion(std::vector<std::uint8_t>& ind,const std::uint8_t* vram,int x0,int x1,bool bg,
                        std::uint8_t sx,std::uint8_t sy,bool flip);
    void drawBullets(std::vector<std::uint8_t>& ind,const std::uint8_t* vram,const std::uint8_t* attr,bool shadow_pass,bool flip);
    void drawSprites(std::vector<std::uint8_t>& ind,const std::uint8_t* vram,bool flip);
    void drawStars(std::vector<std::uint8_t>& ind,bool flip);
};
