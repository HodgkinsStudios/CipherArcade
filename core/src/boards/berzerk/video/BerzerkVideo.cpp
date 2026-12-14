#include "BerzerkVideo.h"
#include <algorithm>
#include <cmath>

namespace board_berzerk {

BerzerkVideo::BerzerkVideo()
    : monitor_type_(MonitorType::WellsGardner),
      framebuffer_(NativeWidth * NativeHeight, 0xff000000u) {
    rebuildPalette();
}

void BerzerkVideo::reset() {
    std::fill(framebuffer_.begin(), framebuffer_.end(), 0xff000000u);
}

void BerzerkVideo::setMonitorType(MonitorType type) {
    if (monitor_type_ == type) return;
    monitor_type_ = type;
    rebuildPalette();
}

// Stern ZPU-1000 RGB output resistor network.  This is the same electrical
// model as MAME's compute_resistor_weights() for Berzerk: two logical inputs
// per channel, a 270-ohm pull-up and either a 750-ohm Wells-Gardner branch or
// the 750||360-ohm Electrohome branch.  A zero-ohm table entry represents the
// direct (unresisted) color-bit path in that legacy network model.
void BerzerkVideo::computeResistorWeights(int firstResistance, double (&weights)[2]) {
    const int resistances[2] = { firstResistance, 0 };
    double raw[2] = { 0.0, 0.0 };

    for (int n = 0; n < 2; ++n) {
        double gGround = 1.0 / 1.0e12;  // no pulldown
        double gVcc = 1.0 / 270.0;      // 270-ohm pull-up
        for (int j = 0; j < 2; ++j) {
            if (resistances[j] == 0) continue;
            if (j == n) gVcc += 1.0 / static_cast<double>(resistances[j]);
            else        gGround += 1.0 / static_cast<double>(resistances[j]);
        }
        const double rGround = 1.0 / gGround;
        const double rVcc = 1.0 / gVcc;
        raw[n] = 255.0 * rGround / (rVcc + rGround);
    }

    const double scale = 255.0 / (raw[0] + raw[1]);
    weights[0] = raw[0] * scale;
    weights[1] = raw[1] * scale;
}

void BerzerkVideo::rebuildPalette() {
    const int electrohomeResistance = static_cast<int>(1.0 / ((1.0 / 750.0) + (1.0 / 360.0)));
    double weights[2];
    computeResistorWeights(monitor_type_ == MonitorType::WellsGardner ? 750 : electrohomeResistance,
                           weights);

    for (int color = 0; color < 16; ++color) {
        const int rb = (color >> 0) & 1;
        const int gb = (color >> 1) & 1;
        const int bb = (color >> 2) & 1;
        const int ib = (color >> 3) & 1;

        // MAME's combine_weights returns a floating value which is then
        // converted to uint8_t by truncation. Preserve that behavior.
        const int r = static_cast<int>(weights[0] * (rb & ib) + weights[1] * rb);
        const int g = static_cast<int>(weights[0] * (gb & ib) + weights[1] * gb);
        const int b = static_cast<int>(weights[0] * (bb & ib) + weights[1] * bb);
        palette_[static_cast<std::size_t>(color)] =
            0xff000000u | (static_cast<u32>(r) << 16) |
            (static_cast<u32>(g) << 8) | static_cast<u32>(b);
    }
}

void BerzerkVideo::render(const std::array<u8,0x2000>& vr,
                          const std::array<u8,0x0800>& cr) {
    // Hardware framebuffer is 256x256; the CRT visible window is y=0x20..0xff.
    // Color RAM selects one nibble for pixels 0..3 and the other for 4..7.
    for (int sy = 0; sy < NativeHeight; ++sy) {
        const int y = sy + 0x20;
        u32* dst = &framebuffer_[static_cast<std::size_t>(sy) * NativeWidth];
        for (int bx = 0; bx < 32; ++bx) {
            const int offs = y * 32 + bx;
            u8 data = vr[static_cast<std::size_t>(offs) & 0x1fff];
            const int colorIndex = ((offs >> 2) & 0x07e0) | (offs & 0x001f);
            const u8 color = cr[static_cast<std::size_t>(colorIndex) & 0x07ff];
            const u32 highPen = palette_[color >> 4];
            const u32 lowPen  = palette_[color & 0x0f];

            for (int bit = 0; bit < 4; ++bit)
                *dst++ = (data & (0x80 >> bit)) ? highPen : 0xff000000u;
            for (int bit = 4; bit < 8; ++bit)
                *dst++ = (data & (0x80 >> bit)) ? lowPen : 0xff000000u;
        }
    }
}

} // namespace board_berzerk
