#pragma once

#include "../core/Types.h"
#include <array>
#include <vector>

namespace board_professorpacman {

class ProfessorPacVideo {
public:
    static const int NativeWidth = 352;
    static const int NativeHeight = 240;
    static const int RawWidth = NativeWidth;
    static const int RawHeight = NativeHeight;

    ProfessorPacVideo();

    // clearVram=true models cold power-on; a board reset leaves screen RAM intact.
    void reset(bool clearVram);

    u8 readVram(u16 offset) const;
    void writeVram(u16 offset, u8 data);

    void pageSelectWrite(u8 data);
    void screenControlWrite(u8 offset, u8 data);
    u8 interceptRead() const { return intercept_; }

    void renderScanline(int screenY, u8 vblank);
    void finishFrame();

    const std::vector<u32>& framebuffer() const { return framebuffer_; }
    const std::vector<u32>& rawFramebuffer() const { return framebuffer_; }

    u8 visiblePage() const { return vispage_; }
    u8 readPage() const { return readpage_; }
    u8 writePage() const { return writepage_; }
    u8 writeMode() const { return writemode_; }
    u16 writeMask() const { return writemask_; }
    u8 vramControl() const { return vw_; }
    u16 paletteEntry(int i) const { return palette_[static_cast<std::size_t>(i & 15)]; }
    u32 paletteRgbEntry(int i) const { return palette_rgb_[static_cast<std::size_t>(i & 15)]; }

private:
    static u32 rgbFrom12Bit(u16 value);
    void refreshPaletteCache(u8 index);

    std::array<u16, 0x4000 * 4> vram_;
    std::array<u16, 16> palette_;
    std::array<u32, 16> palette_rgb_;
    std::array<u8, 4> colormap_;
    u8 intercept_;
    u8 vispage_;
    u8 readpage_;
    u8 readshift_;
    u8 writepage_;
    u8 writemode_;
    u16 writemask_;
    u8 vw_;

    std::vector<u32> framebuffer_;
};

} // namespace board_professorpacman
