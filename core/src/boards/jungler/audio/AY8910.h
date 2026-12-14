#pragma once
// Created by Jacob Hodgkins
#include <array>
#include <cstdint>
#include <functional>

class Jungler_AY8910 {
public:
    explicit Jungler_AY8910(double clock_hz=1789772.625);
    void reset();
    void setPortARead(std::function<std::uint8_t()> cb){port_a_read_=std::move(cb);}
    void setPortBRead(std::function<std::uint8_t()> cb){port_b_read_=std::move(cb);}
    void address(std::uint8_t v){active_=(v>>4)==0;if(active_)addr_=v&0x0f;}
    void dataWrite(std::uint8_t v);
    std::uint8_t dataRead() const;
    // One native AY stream tick.  AY-3-8910 output is clock/8.
    std::array<float,3> tick();
    double streamRate() const { return clock_/8.0; }
    int addressLatch() const {return addr_;}
    std::uint8_t reg(int i) const {return regs_[i&15];}
private:
    struct Tone { std::uint16_t period=0; int count=0; std::uint8_t duty=0,output=0; };
    struct Envelope { std::uint16_t period=0; int count=0,step=0; std::uint8_t hold=0,alternate=0,attack=0,holding=0,volume=0; };
    double clock_;
    std::array<std::uint8_t,16> regs_{};
    std::uint8_t addr_=0;
    bool active_=false;
    std::array<Tone,3> tone_{};
    Envelope env_{};
    int noise_count_=0;
    std::uint8_t noise_prescale_=0;
    std::uint32_t rng_=1;
    std::array<float,16> level_{};
    std::function<std::uint8_t()> port_a_read_,port_b_read_;
    void updateTonePeriod(int ch);
    void updateEnvelopePeriod();
    void restartEnvelope();
    void buildLevelTable();
    void noiseTick();
};
