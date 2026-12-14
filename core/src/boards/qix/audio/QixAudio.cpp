#include "QixAudio.h"
#include "../core/Timing.h"
#include <algorithm>
#include <cmath>

namespace board_qix {

QixAudio::QixAudio()
    : command_(0xff), reply_(0xff), dac_(0x00), volume_(0xff), sample_rem_(0),
      cycle_credit_(0), samples_generated_(0), base_(0), dac_writes_(0), ring_(192000),
      start_(0), count_(0), main_(nullptr), hp_prev_input_(0.0),
      hp_prev_output_(0.0), hp_alpha_(0.0) {
    ram_.fill(0);
    rom_.fill(0xff);
    for (unsigned i = 0; i < attenuation_gain_.size(); ++i)
        attenuation_gain_[i] = attenuation(i);
    const double rc = 1500.0 * 1.0e-6;
    const double dt = 1.0 / 192000.0;
    hp_alpha_ = rc / (rc + dt);
    cpu_.connect([this](u16 a) { return read(a); },
                 [this](u16 a, u8 v) { write(a, v); });

    // Sound-board PIA 4 (U8): port A communicates with the data CPU and
    // port B directly drives the 8-bit DAC.
    pia4_.setReadA([this]() { return command_; });
    pia4_.setWriteA([this](u8 v) { reply_ = v; });
    pia4_.setReadB([]() { return u8(0x00); });
    pia4_.setWriteB([this](u8 v) { dac_ = v; ++dac_writes_; });
    pia4_.setIRQOut([this](bool state) { cpu_.setIRQ(state); });

    // PIA 5 is unused by Qix.  Its unconnected port A has the 6821 pull-ups,
    // while unconnected port B is tri-stated/undefined and MAME resolves it low.
    pia5_.setReadB([]() { return u8(0x00); });
}

void QixAudio::setROM(const std::array<u8, 65536>& rom) {
    rom_ = rom;
}

void QixAudio::connectMainPIA(PIA6821& mainPia) {
    main_ = &mainPia;
    mainPia.setReadA([this]() { return reply_; });
    mainPia.setWriteA([this](u8 v) { command_ = v; });
    mainPia.setWriteB([this](u8 v) { volume_ = v; });

    // Qix cross-connects CA2 from each communication PIA to CA1 on the
    // other one, which is how commands/replies generate IRQs.
    mainPia.setCA2Out([this](bool state) { pia4_.setCA1(state); });
    pia4_.setCA2Out([this](bool state) { if (main_) main_->setCA1(state); });
}

void QixAudio::reset() {
    ram_.fill(0);
    // Reset pin levels come from the two 6821s: communication port-A pins
    // are pulled high, the DAC port-B tri-state resolves low, and the data
    // board volume port-B resolves high through its TS callback.
    command_ = reply_ = 0xff;
    dac_ = 0x00;
    volume_ = 0xff;
    sample_rem_ = 0;
    cycle_credit_ = 0;
    samples_generated_ = base_ = dac_writes_ = 0;
    start_ = count_ = 0;
    hp_prev_input_ = hp_prev_output_ = 0.0;
    pia4_.reset();
    pia5_.reset();
    // The PIA reset callback establishes the DAC's tri-state pin level, but
    // diagnostics count only sound-program writes, not that reset transition.
    dac_writes_ = 0;
    cpu_.reset();
}

u8 QixAudio::read(u16 a) {
    if (a < 0x0080) return ram_[a & 0x7f];
    if (a >= 0x4000 && a < 0x8000) return pia4_.read(a & 3);
    if (a >= 0x2000 && a < 0x4000) return pia5_.read(a & 3);
    if (a >= 0xd000) return rom_[a];
    return 0xff;
}

void QixAudio::write(u16 a, u8 v) {
    if (a < 0x0080) {
        ram_[a & 0x7f] = v;
        return;
    }
    if (a >= 0x4000 && a < 0x8000) {
        pia4_.write(a & 3, v);
        return;
    }
    if (a >= 0x2000 && a < 0x4000) pia5_.write(a & 3, v);
}

double QixAudio::attenuation(unsigned nibble) {
    // Four switched resistors feed a 10K divider on each Qix output channel.
    // With no resistor selected the hardware bypasses the divider (full level).
    if ((nibble & 0x0f) == 0) return 1.0;
    static const double r[4] = {22250.0, 10250.0, 5850.0, 3550.0};
    double conductance = 0.0;
    for (unsigned i = 0; i < 4; ++i)
        if (nibble & (1u << i)) conductance += 1.0 / r[i];
    const double parallel = conductance > 0.0 ? 1.0 / conductance : 1.0e12;
    return parallel / (parallel + 10000.0);
}

s16 QixAudio::sample() {
    const double leftGain = attenuation_gain_[(volume_ >> 4) & 0x0f];
    const double rightGain = attenuation_gain_[volume_ & 0x0f];
    const double monoGain = (leftGain + rightGain) * 0.5;
    const double input = double(int(dac_) - 128) * 128.0 * monoGain;

    // The board AC-couples both DAC outputs through 1.5K / 1uF CR filters.
    // The preserved frontend audio path is mono, so emulate both gain networks and
    // collapse them to mono before this equivalent high-pass stage.
    const double filtered = hp_alpha_ * (hp_prev_output_ + input - hp_prev_input_);
    hp_prev_input_ = input;
    hp_prev_output_ = filtered;

    const int value = int(std::lround(filtered));
    return s16(std::max(-32768, std::min(32767, value)));
}

void QixAudio::append(s16 value) {
    if (count_ < ring_.size()) {
        ring_[(start_ + count_) % ring_.size()] = value;
        ++count_;
    } else {
        ring_[start_] = value;
        start_ = (start_ + 1) % ring_.size();
        ++base_;
    }
    ++samples_generated_;
}

void QixAudio::generateForCpuCycles(int cycles) {
    sample_rem_ += unsigned(cycles) * 192000u;
    while (sample_rem_ >= unsigned(QixTiming::AudioCpuClockHz)) {
        sample_rem_ -= unsigned(QixTiming::AudioCpuClockHz);
        append(sample());
    }
}

int QixAudio::stepCpu() {
    const int cycles = cpu_.step();
    generateForCpuCycles(cycles);
    return cycles;
}

void QixAudio::runCycles(int cycles) {
    int needed = cycles - cycle_credit_;
    if (needed <= 0) {
        cycle_credit_ = -needed;
        return;
    }

    int done = 0;
    while (done < needed)
        done += stepCpu();
    cycle_credit_ = done - needed;
}

void QixAudio::copySamplesSince(u64 index, std::vector<s16>& out, u64& next) const {
    if (index < base_) index = base_;
    if (index > samples_generated_) index = samples_generated_;
    const size_t n = size_t(samples_generated_ - index);
    out.resize(n);
    const size_t offset = size_t(index - base_);
    for (size_t i = 0; i < n; ++i)
        out[i] = ring_[(start_ + offset + i) % ring_.size()];
    next = samples_generated_;
}

} // namespace board_qix
