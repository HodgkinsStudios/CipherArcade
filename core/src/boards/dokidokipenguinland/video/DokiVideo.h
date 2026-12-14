#pragma once
#include "../core/Types.h"
#include "../core/Timing.h"
#include <array>
#include <vector>

namespace board_dokidokipenguinland {

class DokiVideo {
public:
    static const int NativeWidth = static_cast<int>(DokiTiming::VisibleWidth);
    static const int NativeHeight = static_cast<int>(DokiTiming::VisibleHeight);

    DokiVideo();
    void reset(bool clearVram = true);

    u8 readData();
    u8 readStatus();
    void writeData(u8 value);
    void writeControl(u8 value);

    // Called at the TMS9928A display-start point for each raw NTSC scanline.
    void scanline(unsigned rawLine);

    bool irqAsserted() const { return (status_ & 0x80) != 0 && (regs_[1] & 0x20) != 0; }
    const std::vector<u32>& framebuffer() const { return framebuffer_; }
    const std::array<u8, 0x4000>& vram() const { return vram_; }
    const std::array<u8, 8>& registers() const { return regs_; }
    u8 status() const { return status_; }
    u16 address() const { return address_; }
    int mode() const { return mode_; }

private:
    void writeRegister(unsigned reg, u8 value);
    void recalcModeAndTables();
    void renderActiveLine(int y, u32* dst);
    void renderSprites(int y, u32* dst);
    u32 pen(unsigned index) const;
    u32 backdrop() const { return pen(regs_[7] & 0x0f); }

    std::array<u8, 0x4000> vram_;
    std::array<u8, 8> regs_;
    std::vector<u32> framebuffer_;
    u8 status_;
    u8 fifth_sprite_;
    u8 read_ahead_;
    bool control_latch_;
    u16 address_;

    int mode_;
    u16 name_table_;
    u16 color_table_;
    u16 pattern_table_;
    u16 sprite_attr_table_;
    u16 sprite_pattern_table_;
    u16 color_mask_;
    u16 pattern_mask_;
};

} // namespace board_dokidokipenguinland
