#pragma once

#include "Types.h"
#include "../cpu/Z80Bus.h"
#include <array>
#include <vector>

namespace board_pengo {

struct BusStateSnapshot {
    std::array<u8, 0x400> video_ram;
    std::array<u8, 0x400> color_ram;
    std::array<u8, 0x7F0> work_ram;
    std::array<u8, 0x10> sprite_ram;
    std::array<u8, 0x10> sprite_coords;
    bool irq_enable;
    bool sound_enable;
    bool flip_screen;
    bool palette_bank;
    bool colortable_bank;
    bool gfx_bank;
    u8 interrupt_vector;
    std::array<u8, 8> output_latch;
    std::array<u64, 2> coin_counter_pulses;
    u64 watchdog_writes;
};

class PacmanAudio;
class PacmanInput;
class PacmanVideo;
class InspectionHub;
class Z80;

// Sega Pengo board bus.  Internal class name is intentionally kept short so
// the original Pacman Arcade frontend/debug modules can be reused unchanged.
class Bus : public Z80Bus {
public:
    Bus();

    void connect(PacmanVideo* video, PacmanAudio* audio, PacmanInput* input,
                 InspectionHub* inspection, Z80* cpu);
    void powerOnReset();
    void reset();

    // Installs the eight encrypted 4 KiB program ROMs and performs the exact
    // Sega 315-5010 split data/opcode decode used by this Pengo set.
    bool installProgramROM(const std::vector<u8>& encryptedRom);

    u8 read8(u16 address) override;
    u8 fetchOpcode8(u16 address) override;
    u8 peek8(u16 address) const;
    void write8(u16 address, u8 value) override;

    u8 ioRead(u16 port) override;
    void ioWrite(u16 port, u8 value) override;
    u8 interruptAcknowledge(u8 requestedVector) override;

    const std::array<u8, 0x8000>& rom() const { return rom_data_; }
    const std::array<u8, 0x8000>& opcodeRom() const { return rom_opcodes_; }
    const std::array<u8, 0x400>& videoRam() const { return video_ram_; }
    const std::array<u8, 0x400>& colorRam() const { return color_ram_; }
    const std::array<u8, 0x7F0>& workRam() const { return work_ram_; }
    const std::array<u8, 0x10>& spriteRam() const { return sprite_ram_; }
    const std::array<u8, 0x10>& spriteCoords() const { return sprite_coords_; }

    bool irqEnabled() const { return irq_enable_; }
    bool soundEnabled() const { return sound_enable_; }
    bool flipScreen() const { return flip_screen_; }
    bool paletteBank() const { return palette_bank_; }
    bool colorTableBank() const { return colortable_bank_; }
    bool gfxBank() const { return gfx_bank_; }
    bool auxiliaryOutputsConnected() const { return true; }
    bool playerOneLamp() const { return false; }
    bool playerTwoLamp() const { return false; }
    bool coinLockout() const { return false; }
    bool playerOneLampLatch() const { return false; }
    bool playerTwoLampLatch() const { return false; }
    bool coinLockoutLatch() const { return false; }
    u8 interruptVector() const { return 0xFF; }
    const std::array<u8, 8>& outputLatch() const { return output_latch_; }
    u64 coinCounterPulses() const { return coin_counter_pulses_[0] + coin_counter_pulses_[1]; }
    u64 coinCounterPulses(int index) const {
        return index >= 0 && index < 2 ? coin_counter_pulses_[static_cast<std::size_t>(index)] : 0;
    }
    u64 watchdogWrites() const { return watchdog_writes_; }

    BusStateSnapshot captureState() const;
    void restoreState(const BusStateSnapshot& state);

private:
    u8 peekDecoded(u16 address) const;
    void resetLatches();
    void decode3155010(const std::vector<u8>& encryptedRom);

    PacmanVideo* video_;
    PacmanAudio* audio_;
    PacmanInput* input_;
    InspectionHub* inspection_;
    Z80* cpu_;

    std::array<u8, 0x8000> rom_data_;
    std::array<u8, 0x8000> rom_opcodes_;
    std::array<u8, 0x400> video_ram_;
    std::array<u8, 0x400> color_ram_;
    std::array<u8, 0x7F0> work_ram_;
    std::array<u8, 0x10> sprite_ram_;
    std::array<u8, 0x10> sprite_coords_;

    bool irq_enable_;
    bool sound_enable_;
    bool flip_screen_;
    bool palette_bank_;
    bool colortable_bank_;
    bool gfx_bank_;
    u8 interrupt_vector_;
    std::array<u8, 8> output_latch_;
    std::array<u64, 2> coin_counter_pulses_;
    u64 watchdog_writes_;
};

} // namespace board_pengo
