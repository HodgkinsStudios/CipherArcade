#pragma once

#include "Types.h"
#include "../cpu/Z80Bus.h"
#include <array>
#include <vector>

namespace board_berzerk {
class BerzerkAudio;
class BerzerkInput;
class Z80;

class Bus : public Z80Bus {
public:
    Bus();
    void connect(BerzerkAudio* audio, BerzerkInput* input, Z80* cpu);
    bool installProgramROM(const std::vector<u8>& rom);
    void reset(bool cold);

    u8 read8(u16 address) override;
    void write8(u16 address, u8 value) override;
    u8 ioRead(u16 port) override;
    void ioWrite(u16 port, u8 value) override;
    u8 interruptAcknowledge(u8 requestedVector) override;

    const std::array<u8,0x0400>& nvram() const { return nvram_; }
    std::array<u8,0x0400>& nvramMutable() { return nvram_; }
    const std::array<u8,0x2000>& videoRam() const { return video_ram_; }
    const std::array<u8,0x0800>& colorRam() const { return color_ram_; }
    bool irqEnabled() const { return irq_enabled_; }
    bool nmiEnabled() const { return nmi_enabled_; }
    void setV256(bool value) { v256_ = value; }

private:
    static u8 reverse8(u8 v);
    static u8 alu74181(u8 a, u8 b, u8 select);
    void magicWrite(u16 offset, u8 data);
    void magicControl(u8 data);
    u8 interceptV256() const;

    std::array<u8,0x4000> program_rom_;
    std::array<u8,0x0400> nvram_;
    std::array<u8,0x2000> video_ram_;
    std::array<u8,0x0800> color_ram_;
    BerzerkAudio* audio_;
    BerzerkInput* input_;
    Z80* cpu_;
    u8 magic_control_;
    u8 last_shift_data_;
    u8 intercept_;
    bool irq_enabled_;
    bool nmi_enabled_;
    bool led_;
    bool v256_;
};
} // namespace board_berzerk
