// Created by Jacob Hodgkins
#pragma once
#include "../cpu/MB88xx.h"
#include <array>
#include <functional>

namespace board_polepositionii {

class Namco54xx {
public:
    Namco54xx();
    void setProgram(const std::array<u8,0x400>& rom) { cpu_.setProgram(rom); }
    void setOutputCallback(const std::function<void(u8,u8,u8)>& cb) { output_ = cb; publish(); }

    void resetLine(bool released);
    void chipSelect(bool state) { cpu_.setIrqLine(state); }
    void write(u8 data) { command_ = data; }
    int step() { return cpu_.step(); }
    bool resetAsserted() const { return cpu_.resetAsserted(); }
    const MB88xx& cpu() const { return cpu_; }
    u8 output0() const { return out0_; }
    u8 output1() const { return out1_; }
    u8 output2() const { return out2_; }
    u64 dacWrites() const { return dac_writes_; }
    u64 nonzeroDacWrites() const { return nonzero_dac_writes_; }

private:
    void publish();
    MB88xx cpu_;
    u8 command_ = 0;
    u8 out0_ = 0, out1_ = 0, out2_ = 0;
    u64 dac_writes_ = 0, nonzero_dac_writes_ = 0;
    std::function<void(u8,u8,u8)> output_;
};

} // namespace board_polepositionii
