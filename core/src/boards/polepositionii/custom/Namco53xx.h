// Created by Jacob Hodgkins
#pragma once
#include "../cpu/MB88xx.h"
#include <array>
#include <functional>

namespace board_polepositionii {

class Namco53xx {
public:
    Namco53xx();
    void setProgram(const std::array<u8,0x400>& rom) { cpu_.setProgram(rom); }
    void setSteeringCallback(const std::function<u8()>& cb) { steering_ = cb; }
    void setDipCallback(const std::function<u8()>& cb) { dip_ = cb; }
    void resetLine(bool released);
    void chipSelect(bool state) { cpu_.setIrqLine(state); }
    u8 read() const { return port_o_; }
    int step() { return cpu_.step(); }
    bool resetAsserted() const { return cpu_.resetAsserted(); }
    const MB88xx& cpu() const { return cpu_; }
    u8 output() const { return port_o_; }
private:
    u8 readInput(int n);
    MB88xx cpu_;
    u8 port_o_ = 0;
    int steer_accum_ = 0;
    u8 steer_last_ = 0;
    u8 steer_delta_ = 0;
    std::function<u8()> steering_;
    std::function<u8()> dip_;
};

} // namespace board_polepositionii
