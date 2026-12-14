#pragma once

#include "Types.h"
#include "../cpu/Z80Bus.h"
#include <array>
#include <vector>

namespace board_mspacman {

struct BusStateSnapshot {
    std::array<u8, 0x400> video_ram;
    std::array<u8, 0x400> color_ram;
    std::array<u8, 0x400> work_ram;
    std::array<u8, 0x10> sprite_ram;
    std::array<u8, 0x10> sprite_coords;
    bool irq_enable;
    bool sound_enable;
    bool flip_screen;
    bool ms_decode_enabled;
    u8 interrupt_vector;
    std::array<u8, 8> output_latch;
    u64 coin_counter_pulses;
    u64 watchdog_writes;
};

class PacmanAudio;
class PacmanInput;
class PacmanVideo;
class InspectionHub;
class Z80;

class Bus : public Z80Bus {
public:
    Bus();

    void connect(PacmanVideo* video, PacmanAudio* audio, PacmanInput* input,
                 InspectionHub* inspection, Z80* cpu);
    void powerOnReset();
    void reset();

    // Expects 128 KiB: normal 64 KiB decode followed by the decrypted/patched
    // Ms. Pac-Man auxiliary-board decode.
    bool installProgramROM(const std::vector<u8>& rom);

    u8 read8(u16 address);
    u8 peek8(u16 address) const;
    void write8(u16 address, u8 value);

    u8 ioRead(u16 port);
    void ioWrite(u16 port, u8 value);
    u8 interruptAcknowledge(u8 requestedVector);

    const std::array<u8, 0x10000>& rom() const { return ms_decode_enabled_ ? decoded_rom_ : normal_rom_; }
    const std::array<u8, 0x10000>& normalRom() const { return normal_rom_; }
    const std::array<u8, 0x10000>& decodedRom() const { return decoded_rom_; }
    bool msDecodeEnabled() const { return ms_decode_enabled_; }

    const std::array<u8, 0x400>& videoRam() const { return video_ram_; }
    const std::array<u8, 0x400>& colorRam() const { return color_ram_; }
    const std::array<u8, 0x400>& workRam() const { return work_ram_; }
    const std::array<u8, 0x10>& spriteRam() const { return sprite_ram_; }
    const std::array<u8, 0x10>& spriteCoords() const { return sprite_coords_; }

    bool irqEnabled() const { return irq_enable_; }
    bool soundEnabled() const { return sound_enable_; }
    bool flipScreen() const { return flip_screen_; }
    // On the production Ms. Pac-Man conversion the start-lamp outputs remain
    // unpopulated, while output 5006 is connected to coin lockout.
    bool auxiliaryOutputsConnected() const { return true; }
    bool playerOneLamp() const { return false; }
    bool playerTwoLamp() const { return false; }
    bool coinLockout() const { return output_latch_[6] == 0; }
    bool playerOneLampLatch() const { return output_latch_[4] != 0; }
    bool playerTwoLampLatch() const { return output_latch_[5] != 0; }
    bool coinLockoutLatch() const { return output_latch_[6] != 0; }
    u8 interruptVector() const { return interrupt_vector_; }
    const std::array<u8, 8>& outputLatch() const { return output_latch_; }
    u64 coinCounterPulses() const { return coin_counter_pulses_; }
    u64 watchdogWrites() const { return watchdog_writes_; }

    BusStateSnapshot captureState() const;
    void restoreState(const BusStateSnapshot& state);

private:
    u8 peekDecoded(u16 address) const;
    static bool isMsDecodeEnableTrap(u16 address);
    static bool isMsDecodeDisableTrap(u16 address);
    bool isProgramROMAddress(u16 address) const;
    void resetLatches();

    PacmanVideo* video_;
    PacmanAudio* audio_;
    PacmanInput* input_;
    InspectionHub* inspection_;
    Z80* cpu_;

    std::array<u8, 0x10000> normal_rom_;
    std::array<u8, 0x10000> decoded_rom_;
    std::array<u8, 0x400> video_ram_;
    std::array<u8, 0x400> color_ram_;
    std::array<u8, 0x400> work_ram_;
    std::array<u8, 0x10> sprite_ram_;
    std::array<u8, 0x10> sprite_coords_;

    bool irq_enable_;
    bool sound_enable_;
    bool flip_screen_;
    bool ms_decode_enabled_;
    u8 interrupt_vector_;
    std::array<u8, 8> output_latch_;
    u64 coin_counter_pulses_;
    u64 watchdog_writes_;
};

} // namespace board_mspacman
