// Created by Jacob Hodgkins
#pragma once
#include "../cpu/MB88xx.h"
#include <array>
#include <functional>

namespace board_polepositionii {

class Namco51xx {
public:
    Namco51xx();
    void setProgram(const std::array<u8,0x400>& rom) { cpu_.setProgram(rom); }
    void setInputCallback(const std::function<u8(int)>& cb) { input_ = cb; }
    void setOutputCallback(const std::function<void(u8)>& cb) { output_ = cb; }

    void resetLine(bool released);
    void vblank(bool state);
    void rw(bool state) { rw_ = state ? 1 : 0; }
    void chipSelect(bool state) { cpu_.setIrqLine(state); }
    void write(u8 data) { port_o_ = data; }
    u8 read() const { return port_o_; }

    int step() { return cpu_.step(); }
    bool resetAsserted() const { return cpu_.resetAsserted(); }
    const MB88xx& cpu() const { return cpu_; }
    u8 boardOutput() const { return port_p_; }

private:
    MB88xx cpu_;
    u8 port_o_ = 0;
    u8 port_p_ = 0;
    u8 rw_ = 0;
    std::function<u8(int)> input_;
    std::function<void(u8)> output_;
};

} // namespace board_polepositionii
