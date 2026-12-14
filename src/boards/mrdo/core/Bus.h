#pragma once
#include "Types.h"
#include "../cpu/Z80Bus.h"
#include <array>
#include <vector>

namespace board_mrdo {

class MrDoVideo;
class MrDoAudio;
class MrDoInput;
class Z80;

class Bus : public Z80Bus {
public:
    Bus();
    void connect(MrDoVideo* video, MrDoAudio* audio, MrDoInput* input, Z80* cpu);
    void powerOnReset();
    void reset();
    bool installProgramROM(const std::vector<u8>& rom);

    u8 read8(u16 address) override;
    void write8(u16 address, u8 value) override;
    u8 ioRead(u16 port) override;
    void ioWrite(u16 port, u8 value) override;
    u8 interruptAcknowledge(u8 requestedVector) override;
    u8 peek8(u16 address) const;

    const std::array<u8,0x800>& bgVideoRam() const { return bg_vram_; }
    const std::array<u8,0x800>& fgVideoRam() const { return fg_vram_; }
    const std::array<u8,0x100>& spriteRam() const { return sprite_ram_; }
    const std::array<u8,0x1000>& workRam() const { return work_ram_; }

private:
    std::array<u8,0x8000> rom_;
    std::array<u8,0x800> bg_vram_;
    std::array<u8,0x800> fg_vram_;
    std::array<u8,0x100> sprite_ram_;
    std::array<u8,0x1000> work_ram_;
    MrDoVideo* video_;
    MrDoAudio* audio_;
    MrDoInput* input_;
    Z80* cpu_;
};

} // namespace board_mrdo
