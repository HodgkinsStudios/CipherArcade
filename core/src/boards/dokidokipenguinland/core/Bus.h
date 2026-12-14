#pragma once
#include "Types.h"
#include "../cpu/Z80Bus.h"
#include <array>

namespace board_dokidokipenguinland {

class DokiVideo;
class DokiAudio;
class DokiInput;
class Z80;

class Bus : public Z80Bus {
public:
    Bus();
    void connect(DokiVideo* video, DokiAudio* audio, DokiInput* input, Z80* cpu);
    void installROM(const std::array<u8, 0xC000>& rom) { rom_ = rom; }
    void powerOnReset();
    void reset();

    u8 read8(u16 address) override;
    void write8(u16 address, u8 value) override;
    u8 ioRead(u16 port) override;
    void ioWrite(u16 port, u8 value) override;
    u8 interruptAcknowledge(u8 requestedVector) override;

    void syncVdpIrq();
    const std::array<u8, 0xC000>& rom() const { return rom_; }
    const std::array<u8, 0x400>& ram() const { return ram_; }
    u8 ppiControl() const { return ppi_control_; }
    u64 coinCounterPulses() const { return coin_counter_pulses_; }

private:
    u8 ppiRead(int reg) const;
    void ppiWrite(int reg, u8 value);
    void setPortC(u8 value);

    DokiVideo* video_;
    DokiAudio* audio_;
    DokiInput* input_;
    Z80* cpu_;
    std::array<u8, 0xC000> rom_;
    std::array<u8, 0x400> ram_;
    u8 ppi_a_, ppi_b_, ppi_c_, ppi_control_;
    u64 coin_counter_pulses_;
};

} // namespace board_dokidokipenguinland
