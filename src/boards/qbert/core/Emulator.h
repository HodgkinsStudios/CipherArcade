#pragma once

// Created by Jacob Hodgkins

#include "Types.h"
#include "../cpu/I8088.h"
#include "../video/QBertVideo.h"
#include "../audio/QBertAudio.h"
#include "../input/QBertInput.h"
#include "../rom/EmbeddedQBertROM.h"
#include <array>
#include <string>

namespace board_qbert {

class Emulator : public I8088Bus {
public:
    Emulator();
    bool loadEmbeddedRomSet(std::string& error);
    void reset();
    void runFrame();
    bool loadNvramFile(const std::string& path);
    bool saveNvramFile(const std::string& path) const;

    bool romLoaded() const { return rom_loaded_; }
    u64 frameCounter() const { return frame_counter_; }
    u64 machineCycle() const { return machine_cycle_; }

    I8088& cpu() { return cpu_; }
    const I8088& cpu() const { return cpu_; }
    QBertVideo& video() { return video_; }
    const QBertVideo& video() const { return video_; }
    QBertAudio& audio() { return audio_; }
    const QBertAudio& audio() const { return audio_; }
    QBertInput& input() { return input_; }
    const QBertInput& input() const { return input_; }

    // 8088 external memory bus. Gottlieb decodes only the low 16 address bits.
    u8 cpuRead8(u32 address) override;
    void cpuWrite8(u32 address,u8 value) override;

    const std::array<u8,0x400>& videoRam() const { return videoram_; }
    const std::array<u8,0x100>& spriteRam() const { return spriteram_; }
    u8 outputLatch() const { return output_latch_; }
    u64 watchdogWrites() const { return watchdog_writes_; }

private:
    void writeOutput(u8 value);
    void executeCycles(int target);

    I8088 cpu_;
    QBertVideo video_;
    QBertAudio audio_;
    QBertInput input_;
    EmbeddedQBertROM rom_;
    std::array<u8,0x1000> nvram_;
    std::array<u8,0x2000> workram_;
    std::array<u8,0x100> spriteram_;
    std::array<u8,0x400> videoram_;
    std::array<u8,0x1000> charram_;
    bool rom_loaded_;
    u8 output_latch_;
    u64 frame_counter_, machine_cycle_, watchdog_writes_;
    unsigned watchdog_vblanks_;
    int cpu_cycle_debt_;
};

} // namespace board_qbert
