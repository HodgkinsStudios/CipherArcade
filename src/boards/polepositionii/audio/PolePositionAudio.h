#pragma once
#include "../core/Types.h"
#include "../rom/PolePositionROM.h"
#include <array>
#include <vector>

namespace board_polepositionii {

class PolePositionAudio {
public:
    PolePositionAudio();
    void reset();
    void setROM(const PolePositionROM* rom);
    void setEnabled(bool e);
    void resetCustomIO();
    void set52ExactMode(bool enabled) { n52ExactMode_=enabled; }
    bool exact52Mode() const { return n52ExactMode_; }
    void set52ExactOutput(u8 value) { n52ExactOutput_=static_cast<u8>(value&0x0f); }
    void set54ExactMode(bool enabled) { n54ExactMode_=enabled; }
    bool exact54Mode() const { return n54ExactMode_; }
    void set54ExactOutputs(u8 out0,u8 out1,u8 out2);
    void writeSound(u8 index,u8 value){soundRegs_[index&0x3f]=value;}
    u8 readSound(u8 index) const {return soundRegs_[index&0x3f];}
    void writeEngineLSB(u8 v){engineLsb_=v&0x3e; engineOn_=(v&1)!=0;}
    void writeEngineMSB(u8 v){engineMsb_=v&0x3f;}
    void write52(u8 value);
    void write54(u8 value);
    void tick(int cpuCycles);
    void copySamplesSince(u64 cursor,std::vector<s16>& out,u64& next) const;
    u64 samplesGenerated() const{return samplesGenerated_;}
    u64 commands52() const{return commands52_;}
    const std::array<u64,16>& commands54ByClass() const{return commands54ByClass_;}
private:
    enum FilterType { LowPass, HighPass, BandPass };
    struct Filter2 {
        double x0,x1,x2,y0,y1,y2,a1,a2,b0,b1,b2;
        Filter2();
        void reset();
        void setup(FilterType type,double fc,double damp,double gain,double sampleRate);
        void setupOpAmpBandPass(double r1,double r2,double r3,double c1,double c2,double sampleRate);
        double step(double input);
    };

    enum EnvState { EnvOff=0, EnvSustain=1, EnvPause=2, EnvRelease=3 };
    struct Env54 {
        EnvState state;
        u32 pos;
        u32 add;
        int currentVolume;
        int releasePos;
        Env54():state(EnvOff),pos(0),add(0),currentVolume(0),releasePos(0){}
    };

    void appendStereo(s16 left,s16 right);
    void renderWsgSample(int& left,int& right);
    int renderEngineSample();
    int render52Sample();
    int render54Sample();
    void init54Tables();
    void start54A();
    void start54B();
    void advance54Envelope(Env54& env,const std::array<u8,4>& par);
    void step54Noise();
    int calc54Envelope(const Env54& env,bool noiseBit) const;

    const PolePositionROM* rom_;
    bool enabled_,engineOn_;
    u8 engineLsb_,engineMsb_;
    std::array<u8,64> soundRegs_;
    std::array<u32,8> wsgCounter_;
    std::array<std::array<s8,32>,8> waveTable_;

    u64 samplesGenerated_, ringBase_;
    u64 commands52_;
    std::array<u64,16> commands54ByClass_;
    u32 sampleFrac_, enginePhase_;
    static const std::size_t RingCapacity = 524288; // interleaved L/R, ~1.36 s at 192 kHz
    std::vector<s16> ring_;
    std::size_t ringHead_, ringCount_;

    // Engine analog path.
    std::array<Filter2,3> engineFilter_;

    // Firmware-driven 52XX DAC state. Legacy functional HLE is retained only
    // as a fallback/debug path when exact mode is disabled.
    bool n52ExactMode_;
    u8 n52ExactOutput_;
    bool n52Active_;
    u32 n52Start_,n52End_,n52Pos_;
    double n52Phase_;
    Filter2 n52HighPass_,n52LowPass_;
    std::array<double,16> n52DacTable_,n54DacTable_;

    // 54XX noise/effect HLE state. Type A/B follows the documented legacy
    // Namco model; Pole Position type-C mode B is generated internally rather
    // than depending on an external WAV sample.
    int n54Fetch_,n54FetchMode_;
    std::array<u8,4> n54ParA_,n54ParB_;
    std::array<u8,5> n54ParC_;
    Env54 n54A_,n54B_;
    std::array<u32,257> n54Speeds_;
    u32 n54Rng_,n54RngPhase_,n54RngF0_,n54RngF1_,n54RngDelay_,n54RngDelayPhase_;
    bool n54NoiseA_,n54NoiseB_,n54NoisePrev_,n54NoiseBPending_;
    std::array<Filter2,3> n54Filter_;
    bool n54ExactMode_;
    std::array<u8,3> n54ExactOutputs_;
    u8 n54ScreechVolume_;
    u32 n54ScreechPhase_,n54ScreechStep_,n54ScreechRng_;
    Filter2 n54ScreechFilter_;
};

} // namespace board_polepositionii
