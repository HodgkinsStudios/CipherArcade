#pragma once
#include "../core/Types.h"
#include "../cpu/Z80.h"
#include <memory>
#include <vector>

namespace board_rainbowislands {

// Rainbow Islands' YM2151/OPM audio device.
//
// Pass 4 replaces the former floating-point approximation with an OPM-only
// integration of Aaron Giles' BSD-3-Clause YMFM core. The chip runs at the
// verified 4 MHz board clock and naturally produces one YM3012-quantized
// stereo sample every 64 input clocks (62.5 kHz). The two chip outputs are
// mixed to mono with the same 0.50 + 0.50 routing used by the reference board
// driver.
class RainbowAudio : public Z80TimingObserver {
public:
    RainbowAudio();
    ~RainbowAudio();
    RainbowAudio(const RainbowAudio&) = delete;
    RainbowAudio& operator=(const RainbowAudio&) = delete;

    void reset();
    void setEnabled(bool e){ enabled_=e; }
    bool enabled() const { return enabled_; }
    void writeAddress(u8 a);
    void writeData(u8 v);
    u8 readStatus() const;
    u8 outputPort() const;
    bool irq() const;
    void tickSoundCycles(int cycles);
    void onCpuTStates(int tstates) override { tickSoundCycles(tstates); }
    void tickMainCycles(int) {}
    void copySamplesSince(u64 absoluteIndex,std::vector<s16>&out,u64&nextIndex) const;
    u64 samplesGenerated() const { return generated_; }
    u64 registerWrites() const { return register_writes_; }
    u64 keyOnWrites() const { return keyon_writes_; }
    u64 keyOnEvents() const { return keyon_events_; }

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
    bool enabled_=true;
    u8 address_=0;
    u64 generated_=0,base_=0;
    u64 register_writes_=0,keyon_writes_=0,keyon_events_=0;
    u8 key_masks_[8]{};
    std::vector<s16> ring_;
    void emitSample();
};
}
