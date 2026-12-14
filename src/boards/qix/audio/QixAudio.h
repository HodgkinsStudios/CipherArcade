#pragma once
#include "../core/Types.h"
#include "../cpu/M6800.h"
#include "../machine/PIA6821.h"
#include <array>
#include <vector>
#include <cstddef>

namespace board_qix {

class QixAudio {
public:
    QixAudio();
    void setROM(const std::array<u8, 65536>& rom);
    void connectMainPIA(PIA6821& mainPia);
    void reset();
    void runCycles(int cycles);
    int stepCpu();

    u8 soundCommand() const { return command_; }
    u8 soundReply() const { return reply_; }
    u8 dacValue() const { return dac_; }
    u8 volumeValue() const { return volume_; }
    u64 dacWrites() const { return dac_writes_; }
    u64 samplesGenerated() const { return samples_generated_; }
    void copySamplesSince(u64 index, std::vector<s16>& out, u64& next) const;

    M6800& cpu() { return cpu_; }
    PIA6821& pia() { return pia4_; }

private:
    M6800 cpu_;
    PIA6821 pia4_, pia5_;
    std::array<u8, 128> ram_;
    std::array<u8, 65536> rom_;
    u8 command_, reply_, dac_, volume_;
    u32 sample_rem_;
    int cycle_credit_;
    u64 samples_generated_, base_, dac_writes_;
    std::vector<s16> ring_;
    size_t start_, count_;
    PIA6821* main_;
    double hp_prev_input_, hp_prev_output_;
    std::array<double, 16> attenuation_gain_;
    double hp_alpha_;

    u8 read(u16 address);
    void write(u16 address, u8 value);
    void append(s16 value);
    s16 sample();
    static double attenuation(unsigned nibble);
    void generateForCpuCycles(int cycles);
};

} // namespace board_qix
