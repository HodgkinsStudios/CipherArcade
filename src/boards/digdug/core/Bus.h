#pragma once

#include "Types.h"
#include "../cpu/Z80Bus.h"
#include <array>
#include <vector>

namespace board_digdug {

struct BusStateSnapshot {
    std::array<u8,0x400> ram0_video;
    std::array<u8,0x400> ram0_work;
    std::array<u8,0x400> object_ram;
    std::array<u8,0x400> position_ram;
    std::array<u8,0x400> flip_ram;
    std::array<u8,8> misc_latch;
    std::array<u8,8> video_latch;
    std::array<u8,64> earom;
    u8 earom_address;
    u8 earom_data_latch;
    u8 earom_control;
    bool earom_clock;
    u8 io06_control;
    int io51_lastcoins;
    int io51_lastbuttons;
    int io51_credits;
    int io51_coins[2];
    int io51_coins_per_cred[2];
    int io51_creds_per_coin[2];
    int io51_in_count;
    int io51_mode;
    int io51_coincred_mode;
    int io51_remap_joy;
    int io53_count;
    u64 io06_control_writes;
    u64 io06_data_reads;
    u64 io06_data_writes;
    u64 watchdog_writes;
    u64 coin_counter_pulses;
    bool coin_lockout;
};

class PacmanAudio;
class PacmanInput;
class DigDugVideo;
class Z80;

class Bus;

class DigDugCpuBus : public Z80Bus {
public:
    DigDugCpuBus();
    void connect(Bus* board, int cpuIndex);
    u8 read8(u16 address) override;
    void write8(u16 address, u8 value) override;
    u8 ioRead(u16 port) override;
    void ioWrite(u16 port, u8 value) override;
    u8 interruptAcknowledge(u8 requestedVector) override;
private:
    Bus* board_;
    int cpu_index_;
};

class Bus {
public:
    Bus();
    void connect(DigDugVideo* video, PacmanAudio* audio, PacmanInput* input,
                 Z80* mainCpu, Z80* subCpu, Z80* soundCpu);
    void reset(bool cold = false);
    BusStateSnapshot captureState() const;
    void restoreState(const BusStateSnapshot& state);

    bool installProgramROMs(const std::vector<u8>& mainRom,
                            const std::vector<u8>& subRom,
                            const std::vector<u8>& soundRom);

    u8 read8(int cpuIndex, u16 address);
    u8 peek8(int cpuIndex, u16 address) const;
    void write8(int cpuIndex, u16 address, u8 value);
    u8 ioRead(int cpuIndex, u16 port);
    void ioWrite(int cpuIndex, u16 port, u8 value);
    u8 interruptAcknowledge(int cpuIndex, u8 requestedVector);

    DigDugCpuBus& cpuBus(int index) { return cpu_bus_[index]; }

    const std::array<u8,0x400>& videoRam() const { return ram0_video_; }
    const std::array<u8,0x400>& workRam() const { return ram0_work_; }
    const std::array<u8,0x400>& objectRam() const { return object_ram_; }
    const std::array<u8,0x400>& positionRam() const { return position_ram_; }
    const std::array<u8,0x400>& flipRam() const { return flip_ram_; }

    bool mainIrqEnabled() const { return misc_latch_[0] != 0; }
    bool subIrqEnabled() const { return misc_latch_[1] != 0; }
    bool soundNmiEnabled() const { return misc_latch_[2] == 0; }
    bool subordinateResetAsserted() const { return misc_latch_[3] == 0; }
    u8 miscLatch(unsigned i) const { return i < 8 ? misc_latch_[i] : 0; }
    u8 videoLatch(unsigned i) const { return i < 8 ? video_latch_[i] : 0; }

    u8 io06Control() const { return io06_control_; }
    bool io06Active() const { return (io06_control_ & 0x0f) != 0; }
    u64 io06ControlWrites() const { return io06_control_writes_; }
    u64 io06DataReads() const { return io06_data_reads_; }
    u64 io06DataWrites() const { return io06_data_writes_; }
    void io06NmiPulse();

    u64 watchdogWrites() const { return watchdog_writes_; }
    u64 coinCounterPulses() const { return coin_counter_pulses_; }
    bool coinLockout() const { return coin_lockout_; }
    int io51Credits() const { return io51_.credits; }
    int io51Mode() const { return io51_.mode; }
    int io51InputCount() const { return io51_.in_count; }
    int io51CoinageMode() const { return io51_.coincred_mode; }

private:
    struct Namco51State {
        int lastcoins, lastbuttons;
        int credits;
        int coins[2];
        int coins_per_cred[2];
        int creds_per_coin[2];
        int in_count;
        int mode, coincred_mode, remap_joy;
    };

    void resetCustomIO();
    u8 read51();
    void write51(u8 data);
    u8 read53();
    void writeMiscLatch(int bit, bool state);
    void writeVideoLatch(int bit, bool state);
    u8 read06Data();
    void write06Data(u8 value);
    void write06Control(u8 value);
    void writeEaromControl(u8 value);

    DigDugCpuBus cpu_bus_[3];
    DigDugVideo* video_;
    PacmanAudio* audio_;
    PacmanInput* input_;
    Z80* cpus_[3];

    std::array<u8,0x4000> main_rom_;
    std::array<u8,0x2000> sub_rom_;
    std::array<u8,0x1000> sound_rom_;
    std::array<u8,0x400> ram0_video_;
    std::array<u8,0x400> ram0_work_;
    std::array<u8,0x400> object_ram_;
    std::array<u8,0x400> position_ram_;
    std::array<u8,0x400> flip_ram_;
    std::array<u8,8> misc_latch_;
    std::array<u8,8> video_latch_;

    std::array<u8,64> earom_;
    u8 earom_address_;
    u8 earom_data_latch_;
    u8 earom_control_;
    bool earom_clock_;

    u8 io06_control_;
    Namco51State io51_;
    int io53_count_;
    u64 io06_control_writes_;
    u64 io06_data_reads_;
    u64 io06_data_writes_;

    u64 watchdog_writes_;
    u64 coin_counter_pulses_;
    bool coin_lockout_;
};

} // namespace board_digdug
