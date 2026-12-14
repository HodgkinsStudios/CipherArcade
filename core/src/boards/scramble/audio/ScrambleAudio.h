#pragma once
#include "../core/Types.h"
#include <array>
#include <vector>

namespace board_scramble {

class ScrambleAudio {
public:
    ScrambleAudio();
    void reset();
    void setEnabled(bool v) { enabled_=v; }
    bool enabled() const { return enabled_; }
    void selectRegister(int chip, u8 reg);
    void writeData(int chip, u8 value);
    void setFilterOffset(u16 offset);
    u8 readData(int chip, u8 soundLatch, u64 soundCpuCycles) const;
    void tickMainCycles(int cycles);
    void copySamplesSince(u64 absoluteIndex, std::vector<s16>& out, u64& nextIndex) const;
    u64 samplesGenerated() const { return generated_; }
private:
    struct Chip {
        std::array<u8,16> r;
        u8 selected;
        bool active;
        u16 toneCount[3];
        bool toneOutput[3];
        u16 noiseCount;
        bool noisePrescale;
        u32 noiseLfsr;
        u32 envCount;
        int envStep;
        u8 envAttack;
        bool envHold;
        bool envAlternate;
        bool envHolding;
        u8 envVolume;
        Chip();
    };
    struct FilterChannel {
        double cap022;
        double cap047;
        u8 mode;
        FilterChannel():cap022(0.0),cap047(0.0),mode(0){}
    };
    static u8 timerValue(u64 soundCpuCycles);
    static u8 maskedRegisterValue(const Chip& c,u8 reg);
    void writeRegister(Chip& c, u8 reg, u8 value);
    void tickChip(Chip& c);
    int channelLevelIndex(const Chip& c, int ch) const;
    double applyFilter(int chip, int ch, int level);
    s16 generateSample();
    void append(s16 s);

    std::array<Chip,2> chip_;
    std::array<std::array<FilterChannel,3>,2> filter_;
    bool enabled_;
    u32 sampleCycleRemainder_;
    u64 psgTickRemainder_;
    double dcInputPrevious_,dcOutputPrevious_;
    u64 generated_;
    std::vector<s16> ring_;
    std::size_t ringStart_, ringCount_;
    u64 baseIndex_;
};

} // namespace board_scramble
