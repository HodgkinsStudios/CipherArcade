#pragma once
#include "../core/Types.h"
#include <array>
#include <vector>
namespace board_flicky {
class FlickyAudio {
public:
    FlickyAudio();
    void reset();
    void writeSN1(u8 data); // 2 MHz SN76489A, 40% board mix
    void writeSN2(u8 data); // 4 MHz SN76489A, 60% board mix
    void tickBoardCycles(int cycles); // relative 4 MHz board time (kept for tests/tools)
    void advanceToBoardCycle(u64 boardCycle); // absolute 4 MHz board timestamp
    u64 boardCycle() const { return board_cycle_; }
    void copySamplesSince(u64 absoluteIndex, std::vector<s16>& out, u64& nextIndex) const;
    u64 samplesGenerated() const { return samples_generated_; }
private:
    struct PSG {
        int clock;
        std::array<u16,8> reg;
        std::array<u8,4> volume;
        std::array<int,4> period;
        std::array<int,4> count;
        std::array<u8,4> output;
        u8 last_register;
        u32 rng;
        u64 tick_phase;
        PSG();
    };
    static void writePSG(PSG& p, u8 data);
    static void clockPSG(PSG& p);
    static int renderPSG(PSG& p);
    void append(s16 sample);
    PSG sn1_, sn2_;
    u64 sample_phase_; // numerator in 192 kHz / 4 MHz board-clock domain
    u64 board_cycle_;
    u64 samples_generated_, sample_base_;
    std::vector<s16> ring_;
    std::size_t ring_start_, ring_count_;
};
}
