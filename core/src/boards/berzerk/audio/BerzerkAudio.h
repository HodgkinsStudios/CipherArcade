#pragma once
#include "../core/Types.h"
#include <array>
#include <vector>

namespace board_berzerk {

class S14001Speech {
public:
    S14001Speech();
    void reset();
    void setROM(const std::vector<u8>& data);
    void setWord(u8 word) { word_ = word & 0x3f; }
    void pulseStart();
    bool busy() const { return busy_; }
    void setClock(double hz) { clock_hz_ = hz; }
    void setGain(double g) { gain_ = g; }
    double clockHz() const { return clock_hz_; }
    double gain() const { return gain_; }
    double step();

private:
    enum State { Idle, WordWait, CwarMsb, CwarLsb, DarMsb, CtrlBits, Play, Delay };
    u8 read(u16 a) const;
    void halfClock();
    static u8 delta2(bool voiced, u8 quarter, u8 adr, u8 data);
    static void increment(bool voiced, u8 quarter, bool qstart, u8 d, u8 old,
                          u8& nextOld, u8& amount, bool& add);
    static u8 output(bool voiced, bool silence, u8 quarter, bool qstart,
                     u8 oldOut, u8 amount, bool add);

    std::vector<u8> rom_;
    State s1_, s2_;
    bool phase1_, busy_, start_;
    u8 word_, out1_, out2_, old1_, old2_, len1_, len2_, rep1_, rep2_;
    bool stop1_, stop2_, voiced1_, voiced2_, silence1_, silence2_;
    u16 darHi1_, darHi2_, darLo1_, darLo2_, cwar1_, cwar2_, addr1_, addr2_;
    bool darCarry_, quarterCarry_, repeatCarry_, lengthCarry_;
    double clock_hz_, gain_;
};

class BerzerkAudio {
public:
    BerzerkAudio();
    void reset();
    void setSpeechROM(const std::vector<u8>& data) { speech_.setROM(data); }
    void tick(int cpuCycles);
    u8 readRegister(u8 offset);
    void writeRegister(u8 offset, u8 data);

    void copySamplesSince(u64 absoluteIndex, std::vector<s16>& out, u64& nextIndex) const;
    u64 samplesGenerated() const { return samples_generated_; }

private:
    struct Timer {
        u8 cr;
        u16 timer;
        u16 counter;
        bool state;
        int leftovers;
        u64 rises;
    };
    void applyClock(Timer& t, int clocks);
    int updateNoise(int clocks);
    s16 generateSample();
    void append(s16 s);
    void write6840(u8 off, u8 data);
    u8 read6840(u8 off);
    void writeSfx(u8 bank, u8 data);

    static const u64 SampleRate = 192000ULL;
    std::array<Timer,3> timers_;
    u8 msb_latch_, lsb_latch_, sfxctrl_;
    std::array<int,3> volume_;
    u32 lfsr_[4];
    u32 lfsr_oldxor_;
    double clock_frac_;
    double sample_frac_;
    double cpu_sample_frac_;
    double speech_hold_;
    S14001Speech speech_;
    std::vector<s16> ring_;
    std::size_t ring_start_, ring_count_;
    u64 base_index_, samples_generated_;
};

} // namespace board_berzerk
