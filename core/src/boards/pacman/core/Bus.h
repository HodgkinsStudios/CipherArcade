#pragma once

#include "Types.h"
#include "../cpu/Z80Bus.h"
#include <array>
#include <vector>

namespace pacman_core {

struct BusStateSnapshot {
    std::array<u8, 0x400> video_ram;
    std::array<u8, 0x400> color_ram;
    std::array<u8, 0x400> work_ram;
    std::array<u8, 0x10> sprite_ram;
    std::array<u8, 0x10> sprite_coords;
    bool irq_enable;
    bool sound_enable;
    bool flip_screen;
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
    void powerOnReset(); // deterministic initial RAM + board latch reset
    void reset();        // hardware-style reset: writable RAM survives

    bool installProgramROM(const std::vector<u8>& rom);

    u8 read8(u16 address);
    u8 peek8(u16 address) const;
    void write8(u16 address, u8 value);

    u8 ioRead(u16 port);
    void ioWrite(u16 port, u8 value);
    u8 interruptAcknowledge(u8 requestedVector);

    const std::array<u8, 0x4000>& rom() const { return rom_; }
    const std::array<u8, 0x400>& videoRam() const { return video_ram_; }
    u64 videoRamRevision() const { return video_ram_revision_; }
    const std::array<u8, 0x400>& colorRam() const { return color_ram_; }
    const std::array<u8, 0x400>& workRam() const { return work_ram_; }
    const std::array<u8, 0x10>& spriteRam() const { return sprite_ram_; }
    const std::array<u8, 0x10>& spriteCoords() const { return sprite_coords_; }

    bool irqEnabled() const { return irq_enable_; }
    bool soundEnabled() const { return sound_enable_; }
    bool flipScreen() const { return flip_screen_; }
    // Pac-Man software writes latch outputs 4/5/6 as if they were lamps and
    // coin lockout, but verified original Pac-Man/Puckman boards do not wire
    // those outputs to cabinet hardware. Keep the raw latch state observable
    // without inventing physical devices that are not present.
    bool auxiliaryOutputsConnected() const { return false; }
    bool playerOneLamp() const { return false; }
    bool playerTwoLamp() const { return false; }
    bool coinLockout() const { return false; }
    bool playerOneLampLatch() const { return output_latch_[4] != 0; }
    bool playerTwoLampLatch() const { return output_latch_[5] != 0; }
    bool coinLockoutLatch() const { return output_latch_[6] != 0; }
    u8 interruptVector() const { return interrupt_vector_; }
    const std::array<u8, 8>& outputLatch() const { return output_latch_; }
    u64 coinCounterPulses() const { return coin_counter_pulses_; }
    u64 watchdogWrites() const { return watchdog_writes_; }

    // Exact FNV-1a fingerprint of the CPU-visible 0x4000-0x4FFF window.
    // Used by headless deterministic simulation to avoid thousands of plugin ABI calls per episode.
    u64 stateFingerprint4000To4fff() const;

    BusStateSnapshot captureState() const;
    void restoreState(const BusStateSnapshot& state);

private:
    static bool mirrorMatch(u16 address, u16 start, u16 end, u16 mirror, u16& offset);
    u8 peekDecoded(u16 address) const;
    void resetLatches();

    PacmanVideo* video_;
    PacmanAudio* audio_;
    PacmanInput* input_;
    InspectionHub* inspection_;
    Z80* cpu_;

    std::array<u8, 0x4000> rom_;
    std::array<u8, 0x400> video_ram_;
    u64 video_ram_revision_;
    std::array<u8, 0x400> color_ram_;
    std::array<u8, 0x400> work_ram_;
    std::array<u8, 0x10> sprite_ram_;
    std::array<u8, 0x10> sprite_coords_;

    bool irq_enable_;
    bool sound_enable_;
    bool flip_screen_;
    u8 interrupt_vector_;
    std::array<u8, 8> output_latch_;
    u64 coin_counter_pulses_;
    u64 watchdog_writes_;
};

} // namespace pacman_core
