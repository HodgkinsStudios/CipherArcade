#pragma once

// Created by Jacob Hodgkins

#include "../core/Types.h"
#include "../cpu/M6502.h"
#include <array>
#include <vector>

namespace board_qbert {

class QBertAudio : public M6502Bus {
public:
    static const int SourceRate = 192000;
    static const int SoundCrystalHz = 3579545;
    QBertAudio();
    void setSoundROM(const std::array<u8,0x1000>& rom);
    void reset();
    void writeCommand(u8 command);
    void triggerKnocker();
    void advanceMainCpuCycles(int cycles);
    void copySamplesSince(u64 cursor,std::vector<s16>& out,u64& nextCursor) const;
    u64 sampleCursor() const { return base_cursor_ + samples_.size(); }
    u8 lastCommand() const { return last_command_; }
    u64 soundUnsupportedOpcodeCount() const { return cpu_.unsupportedOpcodeCount(); }
    u16 soundPC() const { return cpu_.pc(); }

    u8 m6502Read(u16 address) override;
    void m6502Write(u16 address,u8 value) override;

private:
    void emitSample();
    void runSoundCycles(u64 cycles);
    u8 riotRead(u8 reg);
    void riotWrite(u8 reg,u8 value);
    void riotAdvance(int cycles);
    void updateRiotIRQ();
    void speechDataWrite(u8 data);

    M6502 cpu_;
    std::array<u8,0x1000> rom_;
    std::array<u8,0x80> riot_ram_;
    u8 pa_in_,pa_out_,pa_ddr_,pb_out_,pb_ddr_;
    bool pa7_prev_,edge_positive_,edge_irq_enable_,edge_irq_;
    bool timer_irq_enable_,timer_irq_;
    int timer_shift_;
    s64 timer_count_;
    bool timer_spinning_;
    s64 cycles_since_timeout_;

    std::vector<s16> samples_;
    u64 base_cursor_,sample_phase_,sound_phase_;
    s64 sound_cycle_debt_;
    u8 last_command_,dac_;
    int knocker_age_;
    u32 noise_;

    bool speech_ready_;
    int speech_samples_left_;
    int speech_phase_;
    int speech_freq_;
    int speech_noise_mix_;
    int speech_clock_hz_;
};

} // namespace board_qbert
