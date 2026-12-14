#pragma once
#include "../core/Types.h"
#include "../cpu/Z80.h"
#include "../third_party/ymfm_focus/YamahaFmCore.h"
#include <array>
#include <vector>

namespace board_bubblebobble {

// Bubble Bobble sound board: YM2203 (OPN + YM2149-compatible SSG) + YM3526
// (OPL), both clocked at 3 MHz. FM is generated at each chip's native source
// rate, then mixed/resampled to 48 kHz. The focused FM core follows ymfm's
// digital Yamaha algorithms; analog board filtering remains an approximation.
class BubbleAudio : public Z80TimingObserver {
public:
    BubbleAudio();
    void connectIrqCpu(Z80* cpu){ irq_cpu_=cpu; updateIrq(); }
    void reset();              // full emulator/power-on audio reset
    void chipReset();          // board /SRESET: reset Yamaha state, preserve PCM time/queue
    void setEnabled(bool e){enabled_=e;}
    bool enabled() const{return enabled_;}

    void ym2203Address(u8 v);
    void ym2203Data(u8 v);
    u8 ym2203Status() const;
    u8 ym2203DataRead() const;

    void ym3526Address(u8 v){ym3526_addr_=v;}
    void ym3526Data(u8 v);
    u8 ym3526Status() const;
    u8 ym3526DataRead() const{return 0xff;}

    void tickSoundCycles(int cycles);
    void onCpuTStates(int tstates) override { tickSoundCycles(tstates); }
    bool irqActive() const{return irq_active_;}
    void clearSamples();
    const std::vector<s16>& pendingSamples() const{return samples_;}
    u64 samplesGenerated() const{return samples_generated_;}
    u64 capturedSampleBaseIndex() const{return captured_base_;}
    void copySamplesSince(u64 absoluteIndex,std::vector<s16>& out,u64& nextIndex) const;

    // Read-only visibility used by deterministic board/audio regression tests.
    u8 debugYm2203Register(u8 r) const { return opn_[r]; }
    unsigned debugYm2203Prescale() const { return opn_prescale_; }
    u64 debugClippedSamples() const { return clipped_samples_; }

private:
    void updateIrq();
    void tickTimers(int cycles);
    void clockSsg();
    void updateSsgOutput();
    s16 mixHostSample();

    bool enabled_;
    u8 ym2203_addr_,ym3526_addr_,ym2203_status_,ym3526_status_;
    std::array<u8,256> opn_,opl_;
    std::array<u8,3> opn_freq_high_latch_,opn_multi_high_latch_;
    unsigned opn_prescale_;
    int opn_busy_cycles_;

    u64 opn_timer_a_cycles_,opn_timer_b_cycles_,opl_timer1_cycles_,opl_timer2_cycles_;
    u64 opn_timer_a_period_,opn_timer_b_period_,opl_timer1_period_,opl_timer2_period_;
    bool opn_ta_run_,opn_tb_run_,opn_ta_irq_,opn_tb_irq_;
    bool opl_t1_run_,opl_t2_run_,opl_t1_mask_,opl_t2_mask_;
    bool irq_active_;
    Z80* irq_cpu_;

    ymfocus::YamahaFmCore opn_fm_,opl_fm_;
    u64 opn_fm_accum_,opl_fm_accum_,ssg_accum_,sample_clock_accum_;
    u64 opn_fm_ticks_,opl_fm_ticks_;
    s16 opn_fm_prev_,opn_fm_sample_,opl_fm_prev_,opl_fm_sample_;

    // Native YM2149/SSG state. One engine tick occurs at 3MHz/16 by default.
    std::array<u32,3> ssg_tone_count_;
    std::array<u8,3> ssg_tone_state_;
    u32 ssg_noise_count_,ssg_noise_lfsr_,ssg_env_count_,ssg_env_state_;
    std::array<int32_t,3> ssg_last_;
    std::array<int64_t,3> ssg_accum_out_;
    u32 ssg_accum_count_;

    // AC coupling/DC blocker approximating the physical mono output path.
    double hp_x_prev_,hp_y_prev_;

    u64 samples_generated_,captured_base_,clipped_samples_;
    std::vector<s16> samples_;
};
}
