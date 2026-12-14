#pragma once
#include "../core/Types.h"
#include <array>
#include <vector>

namespace board_spectar {
class SpectarBus;

class SpectarVideo {
public:
    static const int NativeWidth = 256;
    static const int NativeHeight = 256;
    SpectarVideo();
    void reset();
    void render(const SpectarBus& bus);
    static std::array<u32,8> decodePalette(const std::array<u8,3>& latch);
    const std::vector<u32>& framebuffer() const { return framebuffer_; }

private:
    void drawSprite(const SpectarBus& bus, int code, int sx, int sy, u32 color, bool clampY);
    std::vector<u32> framebuffer_;
};

} // namespace board_spectar
