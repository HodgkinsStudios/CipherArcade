#pragma once
#include <array>
#include <cstdint>

namespace board_bubblebobble { namespace ymfocus {

// Focused YM2203/YM3526 FM engine derived from the algorithms documented by
// Aaron Giles' ymfm (BSD-3-Clause).  It intentionally implements only the two
// chips on Bubble Bobble's sound board, keeping the dedicated emulator small.
class YamahaFmCore {
public:
    enum Kind { OPN_YM2203, OPL_YM3526 };
    explicit YamahaFmCore(Kind kind);

    void reset();
    void write(uint8_t reg, uint8_t data);
    void setPrescale(unsigned prescale); // YM2203: 6/3/2; YM3526 fixed 4
    unsigned prescale() const { return prescale_; }
    int16_t clock(); // one native FM sample (clock/(operators*prescale))
    void timerAOverflow(); // supplies CSM key pulse when enabled
    uint8_t reg(uint8_t r) const { return regs_[r]; }

private:
    enum Stage : uint8_t { ATTACK, DECAY, SUSTAIN, RELEASE };
    struct Operator {
        uint32_t phase = 0;
        uint16_t env = 0x3ff;
        uint8_t stage = RELEASE;
        uint8_t keyLive = 0; // direct/rhythm/CSM sources
        uint8_t keyState = 0;
        uint8_t ssgInvert = 0;
    };
    struct Cache {
        uint32_t phaseStep = 0;
        uint32_t totalLevel = 0;
        uint32_t sustain = 0;
        uint8_t rate[4] = {0,0,0,0};
        uint8_t ssgEnable = 0;
        uint8_t ssgMode = 0;
        uint8_t amEnable = 0;
    };

    static uint32_t bit(uint32_t v, unsigned s, unsigned n=1);
    static int32_t clamp32(int32_t v,int32_t lo,int32_t hi);
    static uint8_t effectiveRate(uint32_t raw,uint32_t ksr);
    static uint32_t attenuationIncrement(uint32_t rate,uint32_t index);
    static int32_t detuneAdjustment(uint32_t detune,uint32_t keycode);
    static int16_t roundtripFp(int32_t value);
    static int32_t sineVolume(uint32_t phase,uint32_t attenuation);
    static uint32_t oplKsl(uint32_t block,uint32_t fnum4);

    void setKey(unsigned ch,unsigned op,bool on,unsigned source);
    void applyKey(Operator& op,const Cache& cache);
    void startAttack(Operator& op,const Cache& cache,bool restart=false);
    void startRelease(Operator& op);
    void clockEnvelope(Operator& op,const Cache& cache);
    void clockSsgEg(Operator& op,const Cache& cache);
    int32_t computeVolume(const Operator& op,const Cache& cache,uint32_t phase,uint32_t am) const;

    Cache opnCache(unsigned ch,unsigned logicalOp) const;
    Cache oplCache(unsigned ch,unsigned logicalOp) const;
    void clockOperator(Operator& op,const Cache& cache);
    int32_t outputOpnChannel(unsigned ch);
    int32_t outputOplChannel(unsigned ch,int32_t lfoPm,uint32_t am);
    void clockOplLfo(int32_t& pm,uint32_t& am);

    Kind kind_;
    unsigned prescale_;
    std::array<uint8_t,256> regs_;
    std::array<uint8_t,3> opnHighLatch_;
    std::array<uint8_t,3> opnMultiHighLatch_;
    std::array<Operator,18> ops_;
    std::array<int16_t,9> fb0_,fb1_,fbIn_;
    uint32_t envCounter_;
    uint16_t oplAmCounter_,oplPmCounter_;
    uint32_t oplNoise_;
};

} }
