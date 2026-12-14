#pragma once
#include "Types.h"
#include "../cpu/M6502.h"
#include <array>
#include <cstddef>

namespace board_spectar {
class SpectarInput;
class SpectarAudio;

class SpectarBus final : public M6502Bus {
public:
    SpectarBus();
    void connect(M6502* cpu, SpectarInput* input, SpectarAudio* audio);
    void resetMachineState();
    bool installProgramRom(u16 address, const u8* data, std::size_t size);
    bool installSpriteRom(const u8* data, std::size_t size);

    u8 read(u16 address) override final;
    void write(u16 address, u8 value) override final;
    void vblankInterrupt();

    const std::array<u8,0x400>& videoRam() const { return video_ram_; }
    const std::array<u8,0x800>& charRam() const { return char_ram_; }
    const std::array<u8,0x400>& spriteRom() const { return sprite_rom_; }
    const std::array<u8,3>& colorLatch() const { return color_latch_; }
    u8 sprite1X() const { return sprite1_x_; }
    u8 sprite1Y() const { return sprite1_y_; }
    u8 sprite2X() const { return sprite2_x_; }
    u8 sprite2Y() const { return sprite2_y_; }
    u8 spriteNumber() const { return sprite_number_; }
    u8 spriteEnable() const { return sprite_enable_; }
    u8 interruptCondition() const { return interrupt_condition_; }

private:
    std::array<u8,0x400> ram_;
    std::array<u8,0x400> video_ram_;
    std::array<u8,0x800> char_ram_;
    std::array<u8,0x4000> rom_;
    std::array<u8,0x400> sprite_rom_;
    std::array<u8,3> color_latch_;
    u8 sprite1_x_, sprite1_y_, sprite2_x_, sprite2_y_;
    u8 sprite_number_, sprite_enable_, interrupt_condition_;
    M6502* cpu_;
    SpectarInput* input_;
    SpectarAudio* audio_;
};

} // namespace board_spectar
