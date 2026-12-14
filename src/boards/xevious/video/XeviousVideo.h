#pragma once
// Created by Jacob Hodgkins

#include "../core/Types.h"
#include <array>
#include <vector>

namespace board_xevious {

class XeviousVideo {
public:
    static const int NativeWidth = 224;
    static const int NativeHeight = 288;

    XeviousVideo();
    void reset();

    void installGfx(const std::vector<u8>& foreground,
                    const std::vector<u8>& background,
                    const std::vector<u8>& sprites,
                    const std::vector<u8>& proms);

    void render(const std::array<u8,0x800>& sr1,
                const std::array<u8,0x800>& sr2,
                const std::array<u8,0x800>& sr3,
                const std::array<u8,0x800>& fgc,
                const std::array<u8,0x800>& bgc,
                const std::array<u8,0x800>& fgv,
                const std::array<u8,0x800>& bgv,
                int bgx, int fgx, int bgy, int fgy, bool flip);

    const std::vector<u32>& framebuffer() const { return fb_; }
    void setPaletteMode(int) {}

private:
    std::vector<u8> fgrom_;
    std::vector<u8> bgrom_;
    std::vector<u8> sprrom_;
    std::array<u32,129> colors_{};
    std::array<u8,512> bgpens_{};
    std::array<u8,512> sppens_{};
    std::array<u8,128> fgpens_{};
    std::vector<u32> hw_;
    std::vector<u32> fb_;

    static int bit(const std::vector<u8>& rom, int bitOffset);
    int fgPixel(int code, int x, int y) const;
    int bgPixel(int code, int x, int y) const;
    int spPixel(int code, int x, int y) const;
    void plotHw(int x, int y, u8 indirect);
    void drawSpriteTile(int code, int color, bool flipX, bool flipY, int sx, int sy);
};

} // namespace board_xevious
