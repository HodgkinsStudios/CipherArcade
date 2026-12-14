#pragma once
#include "../core/Types.h"
#include "../core/Timing.h"
#include "MCS48.h"
#include <array>
#include <vector>

namespace board_mariobros {
class MarioAudio {
public:
    MarioAudio();
    void reset();
    void setSoundROM(const std::vector<u8>& rom);
    void writeTune(u8 data);
    void walkPulse(int player);
    void sampleTrigger(int index, u8 data);
    void tick(int boardCycles);
    void copySamplesSince(u64 absoluteIndex, std::vector<s16>& out, u64& nextIndex) const;
    u64 samplesGenerated() const { return samples_generated_; }
    u8 tuneLatch() const { return tune_latch_; }
    u64 mcuInstructions() const { return mcu_.instructionsExecuted(); }
    u64 mcuDacWrites() const { return mcu_.dacWrites(); }
    u64 mcuIllegalOpcodes() const { return mcu_.illegalOpcodes(); }
    u16 mcuPC() const { return mcu_.pc(); }
private:
    struct AnalogVoice { u32 phase; u32 increment; s32 amplitude; int remaining; int decay; bool noise; };
    s16 generateSample();
    void triggerAnalog(int slot, double hz, int amplitude, int milliseconds, int decay, bool noise);
    void append(s16 sample);
    void updateMcuInputs();

    std::vector<u8> sound_rom_;
    MCS48 mcu_;
    std::array<AnalogVoice,3> analog_;
    u8 tune_latch_, sample_latch1_, sample_latch3_;
    bool death_irq_, skid_active_;
    int walk_low_cycles_[2];

    u64 mcu_phase_, sample_phase_, samples_generated_, capture_base_;
    std::vector<s16> ring_;
    std::size_t ring_start_, ring_count_;
    u32 noise_lfsr_;
    s32 dac_filter_, dac_dc_;
};
}
