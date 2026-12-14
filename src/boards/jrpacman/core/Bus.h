#pragma once

#include "Types.h"
#include "../cpu/Z80Bus.h"
#include <array>
#include <vector>

namespace board_jrpacman {

struct BusStateSnapshot {
    // Jr. Pac-Man physically has one 0x800-byte video RAM window.  Keep the
    // original project's two 0x400 chunks so the debugger/AI interfaces remain
    // source-compatible: video_ram is 0x4000-0x43ff, color_ram is 0x4400-0x47ff.
    std::array<u8, 0x400> video_ram;
    std::array<u8, 0x400> color_ram;
    std::array<u8, 0x7F0> work_ram;
    std::array<u8, 0x10> sprite_ram;
    std::array<u8, 0x10> sprite_coords;
    bool irq_enable;
    bool sound_enable;
    bool flip_screen;
    u8 interrupt_vector;
    std::array<u8, 8> output_latch;
    std::array<u8, 8> video_latch;
    u8 scroll;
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

    bool installProgramROM(const std::vector<u8>& rom);

    u8 read8(u16 address);
    u8 peek8(u16 address) const;
    void write8(u16 address, u8 value);

    u8 ioRead(u16 port);
    void ioWrite(u16 port, u8 value);
    u8 interruptAcknowledge(u8 requestedVector);

    const std::array<u8, 0x10000>& rom() const { return rom_; }
    const std::array<u8, 0x400>& videoRam() const { return video_ram_; }
    const std::array<u8, 0x400>& colorRam() const { return color_ram_; }
    const std::array<u8, 0x7F0>& workRam() const { return work_ram_; }
    const std::array<u8, 0x10>& spriteRam() const { return sprite_ram_; }
    const std::array<u8, 0x10>& spriteCoords() const { return sprite_coords_; }

    bool irqEnabled() const { return irq_enable_; }
    bool soundEnabled() const { return sound_enable_; }
    bool flipScreen() const { return flip_screen_; }
    bool auxiliaryOutputsConnected() const { return false; }
    bool playerOneLamp() const { return false; }
    bool playerTwoLamp() const { return false; }
    bool coinLockout() const { return false; }
    bool playerOneLampLatch() const { return output_latch_[4] != 0; }
    bool playerTwoLampLatch() const { return output_latch_[5] != 0; }
    bool coinLockoutLatch() const { return output_latch_[6] != 0; }
    u8 interruptVector() const { return interrupt_vector_; }
    const std::array<u8, 8>& outputLatch() const { return output_latch_; }
    const std::array<u8, 8>& videoLatch() const { return video_latch_; }
    u8 scroll() const { return scroll_; }
    u64 coinCounterPulses() const { return coin_counter_pulses_; }
    u64 watchdogWrites() const { return watchdog_writes_; }

    BusStateSnapshot captureState() const;
    void restoreState(const BusStateSnapshot& state);

private:
    u8 peekDecoded(u16 address) const;
    void resetLatches();
    void applyVideoLatches();

    PacmanVideo* video_;
    PacmanAudio* audio_;
    PacmanInput* input_;
    InspectionHub* inspection_;
    Z80* cpu_;

    // Keep a full CPU-address-sized ROM image.  Only 0000-3fff and 8000-dfff
    // are decoded by Jr. Pac-Man, but decryption is address-dependent across
    // the entire 64 KiB image.
    std::array<u8, 0x10000> rom_;
    std::array<u8, 0x400> video_ram_;
    std::array<u8, 0x400> color_ram_;
    std::array<u8, 0x7F0> work_ram_;
    std::array<u8, 0x10> sprite_ram_;
    std::array<u8, 0x10> sprite_coords_;

    bool irq_enable_;
    bool sound_enable_;
    bool flip_screen_;
    u8 interrupt_vector_;
    std::array<u8, 8> output_latch_;
    std::array<u8, 8> video_latch_;
    u8 scroll_;
    u64 coin_counter_pulses_;
    u64 watchdog_writes_;
};

} // namespace board_jrpacman
