#pragma once
#include "../core/Types.h"
#include <array>

namespace board_mrdo {

class SN76489 {
public:
    SN76489();
    void reset();
    void write(u8 data);
    void tickInputClock();
    void tickInputClocks(int clocks);
    s16 output() const;
    u64 writes() const { return writes_; }

private:
    void recomputeTone(int ch);
    void recomputeNoise();
    void clockDividerEvent();

    std::array<u16, 8> reg_;
    std::array<int, 4> period_;
    std::array<int, 4> count_;
    std::array<u8, 4> output_;
    std::array<int, 16> volume_;
    int last_register_;
    u16 rng_;
    int divider_;
    u64 writes_;
};

} // namespace board_mrdo
