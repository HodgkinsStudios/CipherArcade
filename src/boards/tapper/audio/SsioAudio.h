#pragma once
#include "../core/Types.h"
#include <array>
#include <vector>

namespace board_tapper {

class SsioAudio {
public:
    SsioAudio();

    void reset();
    void setModulationProm(const std::vector<u8>& prom);

    void ayAddress(int chip, u8 value);
    void ayData(int chip, u8 value);
    u8 ayRead(int chip) const;

    // The emulated SSIO PSG clock is 2 MHz.  We keep a deterministic 192 kHz
    // capture stream so the host backend can downsample exactly 4:1 to 48 kHz.
    // Each generated index is one stereo frame (left=AY0, right=AY1), matching
    // the MCR SSIO routing used by Tapper.
    void tickMainCycles(int cycles);
    void copyStereoSamplesSince(u64 absoluteFrame, std::vector<s16>& interleaved, u64& nextFrame) const;
    // Compatibility/debug helper: deterministic mono fold-down of the stereo source.
    void copySamplesSince(u64 absoluteFrame, std::vector<s16>& out, u64& nextFrame) const;
    u64 samplesGenerated() const { return generated_; }

private:
    struct Ay {
        bool active = false;
        u8 sel = 0;
        std::array<u8, 16> r{};
        double tonePhase[3]{0.5, 0.5, 0.5};
        double noisePhase = 0.0;
        u32 lfsr = 1;
        double envPhase = 0.0;
        int envStep = 0;
        int envAttackMask = 0;
        bool envAlternate = false;
        bool envHold = false;
        bool envHolding = false;
    };

    struct StereoFrame { s16 left; s16 right; };

    Ay ay_[2];
    std::array<std::array<u8, 3>, 2> duty_{};
    std::array<double, 16> dutyGain_{};
    bool modulationPromReady_;
    bool mute_;
    u64 sampleClockAccumulator_;
    double dcPrevInput_[2];
    double dcPrevOutput_[2];
    u64 generated_;
    u64 base_;
    std::vector<StereoFrame> ring_;
    std::size_t ringStart_;
    std::size_t ringCount_;

    void updatePort(int chip, int reg, u8 data);
    void updatePortDirections(int chip, u8 oldEnable, u8 newEnable);
    void resetEnvelope(Ay& ay);
    void advanceEnvelope(Ay& ay);
    bool advanceNoise(Ay& ay);
    double channel(Ay& ay, int channelIndex, int chip, bool noise);
    double chipSample(int chip);
    StereoFrame sample();
    void append(const StereoFrame& value);
};

} // namespace board_tapper
