// Created by Jacob Hodgkins
#pragma once
#include "../cpu/MB88xx.h"
#include <array>
#include <functional>

namespace board_polepositionii {

class Namco52xx {
public:
    Namco52xx();
    void setProgram(const std::array<u8,0x400>& rom) { cpu_.setProgram(rom); }
    void setSampleROM(const std::array<u8,0x8000>* rom) { sample_rom_ = rom; }
    void setOutputCallback(const std::function<void(u8)>& cb) { output_ = cb; publish(); }

    void resetLine(bool released);
    void chipSelect(bool state) { cpu_.setIrqLine(state); }
    void write(u8 data) { command_ = data; }
    int step() { return cpu_.step(); }
    bool resetAsserted() const { return cpu_.resetAsserted(); }
    const MB88xx& cpu() const { return cpu_; }
    u16 sampleAddress() const { return address_; }
    u8 dacOutput() const { return dac_output_; }
    u64 dacWrites() const { return dac_writes_; }

private:
    u8 sampleByte() const;
    void publish();
    MB88xx cpu_;
    const std::array<u8,0x8000>* sample_rom_ = 0;
    u8 command_ = 0;
    u16 address_ = 0;
    u8 dac_output_ = 0;
    u64 dac_writes_ = 0;
    std::function<void(u8)> output_;
};

} // namespace board_polepositionii
