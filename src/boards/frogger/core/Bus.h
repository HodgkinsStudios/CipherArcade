#pragma once

#include <array>
#include "Types.h"
#include "../cpu/Z80Bus.h"

namespace board_frogger {

class FroggerInput;
class FroggerAudio;
class Z80;

class FroggerMainBus : public Z80Bus {
public:
    FroggerMainBus();

    void connect(FroggerInput* input, FroggerAudio* audio, Z80* soundCpu,
                 u8* soundLatch, u8* soundControl);
    void reset();
    void loadProgram(const std::array<u8, 0x4000>& rom);

    u8 read8(u16 address) override;
    void write8(u16 address, u8 value) override;
    u8 ioRead(u16 port) override;
    void ioWrite(u16 port, u8 value) override;

    const std::array<u8, 0x400>& videoRam() const { return video_ram_; }
    const std::array<u8, 0x100>& objectRam() const { return object_ram_; }
    bool irqEnabled() const { return irq_enabled_; }
    bool flipX() const { return flip_x_; }
    bool flipY() const { return flip_y_; }
    u64 watchdogReads() const { return watchdog_reads_; }

private:
    static bool mirroredAddress(u16 address, u16 base);
    static bool portAInput(u8 control) { return (control & 0x10u) != 0; }
    static bool portBInput(u8 control) { return (control & 0x02u) != 0; }
    static bool portCUpperInput(u8 control) { return (control & 0x08u) != 0; }
    static bool portCLowerInput(u8 control) { return (control & 0x01u) != 0; }
    static u8 readPortCMode0(u8 externalValue, u8 outputLatch, u8 control);

    u8 readPpi(u16 address);
    void writePpi(u16 address, u8 value);
    u8 ppi0Read(int reg) const;
    u8 ppi1Read(int reg) const;
    void ppi0Write(int reg, u8 value);
    void ppi1Write(int reg, u8 value);
    void setPpi0Control(u8 value);
    void setPpi1Control(u8 value);
    void driveSoundLatch(u8 value);
    void driveSoundControl(u8 value);

    std::array<u8, 0x4000> rom_;
    std::array<u8, 0x800> work_ram_;
    std::array<u8, 0x400> video_ram_;
    std::array<u8, 0x100> object_ram_;

    FroggerInput* input_;
    FroggerAudio* audio_;
    Z80* sound_cpu_;
    u8* sound_latch_;
    u8* sound_control_;
    u8 ppi0_control_;
    u8 ppi1_control_;
    std::array<u8, 3> ppi0_output_;
    std::array<u8, 3> ppi1_output_;
    bool irq_enabled_;
    bool flip_x_;
    bool flip_y_;
    bool coin0_;
    bool coin1_;
    u64 watchdog_reads_;
};

class FroggerSoundBus : public Z80Bus {
public:
    FroggerSoundBus();

    void connect(FroggerAudio* audio, Z80* soundCpu, u8* soundLatch);
    void reset();
    void loadProgram(const std::array<u8, 0x2000>& rom);

    u8 read8(u16 address) override;
    void write8(u16 address, u8 value) override;
    u8 ioRead(u16 port) override;
    void ioWrite(u16 port, u8 value) override;

    u8 interruptAcknowledge(u8 requestedVector) override;

private:
    u8 timerValue() const;

    std::array<u8, 0x2000> rom_;
    std::array<u8, 0x400> ram_;
    FroggerAudio* audio_;
    Z80* sound_cpu_;
    u8* sound_latch_;
};

} // namespace board_frogger
