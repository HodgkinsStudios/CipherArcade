#pragma once
#include "../core/Types.h"
#include <array>
#include <vector>
namespace invemu {
class SpaceInvadersVideo {
public:
    static const int NativeWidth=224;
    static const int NativeHeight=260;
    SpaceInvadersVideo();
    void reset();
    void render(const std::array<u8,0x6000>& memory,bool flip=false);
    const std::vector<u32>& framebuffer() const { return framebuffer_; }
private:
    std::vector<u32> framebuffer_;
};
}
