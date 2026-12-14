// Created by Jacob Hodgkins.
#pragma once
#include "Types.h"
#include "../cpu/Z80Bus.h"
#include <array>
#include <vector>

namespace board_galaxian {
class GalaxianInput;
class GalaxianAudio;
class GalaxianVideo;

class Bus : public Z80Bus {
public:
    Bus();
    void connectDevices(GalaxianInput* input, GalaxianAudio* audio, GalaxianVideo* video);
    void reset(bool clearRam);
    void installProgramROM(const std::vector<u8>& rom);
    void setRasterPosition(int y, int masterX) { raster_y_=y; raster_master_x_=masterX; }

    u8 read8(u16 address) override;
    void write8(u16 address,u8 value) override;
    u8 ioRead(u16) override { return 0xff; }
    void ioWrite(u16,u8) override {}

    const std::array<u8,0x400>& videoRam() const { return video_ram_; }
    const std::array<u8,0x100>& objectRam() const { return object_ram_; }
    bool irqEnabled() const { return irq_enabled_; }
    u64 watchdogReads() const { return watchdog_reads_; }

    bool startLamp1() const { return start_lamps_[0]; }
    bool startLamp2() const { return start_lamps_[1]; }
    bool coinLocked() const { return coin_locked_; }
    u64 coinCounter() const { return coin_counter_; }

private:
    void flushCurrentVideoScanline();

    std::array<u8,0x4000> rom_;
    std::array<u8,0x400> ram_;
    std::array<u8,0x400> video_ram_;
    std::array<u8,0x100> object_ram_;
    GalaxianInput* input_;
    GalaxianAudio* audio_;
    GalaxianVideo* video_;
    bool irq_enabled_;
    int raster_y_, raster_master_x_;
    u64 watchdog_reads_;
    std::array<bool,2> start_lamps_;
    bool coin_locked_;
    bool coin_counter_line_;
    u64 coin_counter_;
};
} // namespace board_galaxian
