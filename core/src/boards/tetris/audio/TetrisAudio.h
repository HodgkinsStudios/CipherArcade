#pragma once
#include "../core/Types.h"
#include <array>
#include <cstddef>
#include <vector>

namespace board_tetris {

// Digital POKEY model for the two Atari Tetris sound chips.
//
// The channel divider/borrow timing, polynomial sources, AUDCTL joining,
// high-clock modes and high-pass filters are clocked at the native POKEY
// clock (the same 14.318181 MHz / 8 clock as the 6502 on this board).
// The analog resistor/op-amp stage is intentionally represented by a bounded
// linear DAC conversion at the host-output boundary; all game-visible digital
// timing remains clock driven.
class PokeyChip {
public:
    PokeyChip();

    void reset();
    void clock();
    void write(u8 reg, u8 value);
    u8 read(u8 reg, u8 allpot);

    // Sum of the four active 4-bit channel DAC values (0..60).
    int linearLevel() const;
    u8 regValue(int i) const;

private:
    struct Channel {
        u8 audf;
        u8 audc;
        int counter;
        int borrow;
        bool output;
        bool filter_sample;

        Channel();
        void resetCounter();
        bool increment(int borrowDelay);
        bool checkBorrow();
    };

    void incrementChannel(int ch, int borrowDelay);
    void processChannel(int ch);
    void recomputeLevel();
    static bool poly4Bit(u32 index);
    static bool poly5Bit(u32 index);
    static bool poly9Bit(u32 index);
    static bool poly17Bit(u32 index);
    static u8 poly9Byte(u32 index);
    static u8 poly17Byte(u32 index);

    std::array<Channel,4> channels_;
    u8 audctl_;
    u8 skctl_;
    u8 irqen_;
    u8 irqst_;      // internally active high, like the reference implementation
    u8 skstat_;     // internally active high; read is inverted
    u8 kbcode_;
    u8 serin_;
    u8 serout_;
    u8 allpot_;
    std::array<u8,8> pot_;
    int pot_counter_;

    int clk28_;
    int clk114_;
    u32 p4_;
    u32 p5_;
    u32 p9_;
    u32 p17_;
    int level_;
};

class TetrisAudio {
public:
    static constexpr int HostSampleRate = 192000;

    TetrisAudio();
    void reset();
    PokeyChip& chip(int i) { return chips_[i & 1]; }
    const PokeyChip& chip(int i) const { return chips_[i & 1]; }

    // Advance both POKEYs by native chip/CPU clocks and generate host samples
    // through an exact integer clock-rate accumulator.
    void tick(int cpuCycles);

    void copySamplesSince(u64 absoluteIndex, std::vector<s16>& out, u64& nextIndex) const;
    u64 samplesGenerated() const { return samples_generated_; }

private:
    static constexpr std::size_t MaxCapture = 192000;
    void append(s16 value);

    std::array<PokeyChip,2> chips_;
    u64 sample_phase_;
    u64 samples_generated_;
    u64 base_index_;
    std::vector<s16> capture_;
    std::size_t ring_start_;
    std::size_t ring_size_;
};

} // namespace board_tetris
