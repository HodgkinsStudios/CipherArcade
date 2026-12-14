#pragma once
#include "../core/Types.h"
#include <array>
#include <vector>

namespace board_berzerk {

class BerzerkVideo {
public:
    static const int NativeWidth = 256;
    static const int NativeHeight = 224;

    enum class MonitorType {
        WellsGardner = 0,
        Electrohome = 1
    };

    BerzerkVideo();
    void reset();
    void render(const std::array<u8,0x2000>& videoRam,
                const std::array<u8,0x0800>& colorRam);
    const std::vector<u32>& framebuffer() const { return framebuffer_; }

    void setMonitorType(MonitorType type);
    MonitorType monitorType() const { return monitor_type_; }
    u32 paletteColor(u8 color) const { return palette_[color & 0x0f]; }

private:
    void rebuildPalette();
    static void computeResistorWeights(int firstResistance, double (&weights)[2]);

    MonitorType monitor_type_;
    std::array<u32,16> palette_;
    std::vector<u32> framebuffer_;
};

} // namespace board_berzerk
