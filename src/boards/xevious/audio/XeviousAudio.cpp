// Created by Jacob Hodgkins
#include "XeviousAudio.h"
#include <algorithm>
#include <cmath>

namespace board_xevious {
namespace {
const std::size_t kRingCapacity = 192000;
const double kSampleRate = 192000.0;
const double kPi = 3.14159265358979323846;
}

XeviousAudio::XeviousAudio() : ring_(kRingCapacity) { reset(); }

void XeviousAudio::Biquad::configureBandPass(double sampleRate,double frequency,double q,double gain) {
    const double w0=2.0*kPi*frequency/sampleRate;
    const double alpha=std::sin(w0)/(2.0*q);
    const double a0=1.0+alpha;
    // RBJ constant-skirt-gain band-pass.  Component-derived centre frequencies
    // are used below; this is the numerical equivalent of the analog filtering
    // stage rather than command-level sound synthesis.
    b0=(alpha*gain)/a0;
    b1=0.0;
    b2=(-alpha*gain)/a0;
    a1=(-2.0*std::cos(w0))/a0;
    a2=(1.0-alpha)/a0;
}

double XeviousAudio::Biquad::process(double x) {
    const double y=b0*x+z1;
    z1=b1*x-a1*y+z2;
    z2=b2*x-a2*y;
    return y;
}

void XeviousAudio::reset() {
    enabled_=true;
    regs_.fill(0);
    waveform_.fill(0);
    for (auto& voice : voices_) voice=Voice();
    out54_.fill(0);

    // Galaga/Xevious 54XX analog network values (MAME galaga_a.cpp):
    // channel 1: ~106.6k/220k with 1 nF caps -> ~1.04 kHz
    // channel 2: ~53.6k/150k with 10 nF caps -> ~178 Hz
    // channel 3: ~156.6k/470k with 10 nF caps -> ~59 Hz
    // Mixer resistors are 33k,33k,10k respectively; fold those relative gains
    // into the filters to retain the board's channel balance.
    filter54_[0].configureBandPass(kSampleRate,58.7,0.70,3.30);   // 54XX output 0 -> analog CH3
    filter54_[1].configureBandPass(kSampleRate,177.6,0.70,1.00);  // output 1 -> CH2
    filter54_[2].configureBandPass(kSampleRate,1039.0,0.70,1.00); // output 2 -> CH1
    for (auto& f:filter54_) f.reset();

    ring_start_=0; ring_count_=0; base_index_=0; total_samples_=0; cycle_rem_=0;
}

void XeviousAudio::setWaveformPROM(const std::vector<u8>& prom) {
    waveform_ready_=prom.size()>=0x100;
    for (std::size_t i=0;i<0x100 && i<prom.size();++i)
        waveform_[i]=static_cast<s8>((prom[i]&0x0f)-8);
}

void XeviousAudio::writeRegister(u8 index,u8 value) {
    if (index>=0x20) return;
    regs_[index]=value&0x0f;
    rebuild(index);
}

void XeviousAudio::rebuild(int index) {
    int channel=-1;
    if (index>=5 && index<=0x1f) {
        if (index<0x10) channel=(index-5)/5;
        else if (index==0x10) channel=0;
        else channel=(index-0x11)/5;
    }
    if (channel<0 || channel>2) return;
    Voice& voice=voices_[channel];
    const int relative=index-channel*5;
    if (relative==5) { voice.waveform=regs_[index]&7; return; }
    if (relative>=0x10 && relative<=0x14) {
        u32 frequency=(channel==0)?regs_[0x10]:0;
        frequency+=u32(regs_[channel*5+0x11])<<4;
        frequency+=u32(regs_[channel*5+0x12])<<8;
        frequency+=u32(regs_[channel*5+0x13])<<12;
        frequency+=u32(regs_[channel*5+0x14])<<16;
        voice.frequency=frequency;
        return;
    }
    if (relative==0x15) voice.volume=regs_[index]&0x0f;
}

void XeviousAudio::set54xxOutputs(u8 ch0,u8 ch1,u8 ch2) {
    out54_[0]=ch0&0x0f;
    out54_[1]=ch1&0x0f;
    out54_[2]=ch2&0x0f;
}

double XeviousAudio::dac54(u8 nibble) {
    // Four-bit resistor ladder: 47k, 22k, 10k, 4.7k.  Return normalized
    // conductance-weighted voltage.  Bit 3 is the highest-weight bit.
    static const double conductance[4]={1.0/47000.0,1.0/22000.0,1.0/10000.0,1.0/4700.0};
    const double total=conductance[0]+conductance[1]+conductance[2]+conductance[3];
    double value=0.0;
    for (int bit=0;bit<4;++bit) if (nibble&(1u<<bit)) value+=conductance[bit];
    return value/total;
}

s16 XeviousAudio::sample() {
    if (!enabled_) return 0;
    double mix=0.0;
    if (waveform_ready_) {
        for (auto& voice:voices_) {
            if (!voice.volume) continue;
            const u32 position=(voice.accumulator>>16)&31;
            const u32 waveIndex=(u32(voice.waveform&7)<<5)|position;
            mix += double(waveform_[waveIndex])*double(voice.volume)*64.0;
            voice.accumulator += voice.frequency;
        }
    }

    // The MCU, not this mixer, creates the envelopes/noise patterns.  We only
    // turn its three four-bit output voltages into the board's filtered audio.
    const double v0=dac54(out54_[0])-0.5;
    const double v1=dac54(out54_[1])-0.5;
    const double v2=dac54(out54_[2])-0.5;
    const double discrete = filter54_[0].process(v0)
                          + filter54_[1].process(v1)
                          + filter54_[2].process(v2);
    mix += discrete*5200.0;

    if (mix>32767.0) mix=32767.0;
    if (mix<-32768.0) mix=-32768.0;
    return static_cast<s16>(mix);
}

void XeviousAudio::append(s16 value) {
    if (ring_count_==kRingCapacity) {
        ring_start_=(ring_start_+4096)%kRingCapacity;
        ring_count_-=4096;
        base_index_+=4096;
    }
    ring_[(ring_start_+ring_count_)%kRingCapacity]=value;
    ++ring_count_; ++total_samples_;
}

void XeviousAudio::tick(int cpuCycles) {
    if (cpuCycles<=0) return;
    const u32 total=cycle_rem_+u32(cpuCycles);
    u32 samples=total/16; // 3.072 MHz / 16 = 192 kHz host handoff rate.
    cycle_rem_=total%16;
    while (samples--) append(sample());
}

void XeviousAudio::copySamplesSince(u64 index,std::vector<s16>& out,u64& next) const {
    out.clear();
    const u64 oldest=base_index_;
    const u64 newest=base_index_+ring_count_;
    if (index<oldest) index=oldest;
    if (index>newest) index=newest;
    const std::size_t offset=std::size_t(index-oldest);
    const std::size_t count=ring_count_-offset;
    out.reserve(count);
    for (std::size_t i=0;i<count;++i)
        out.push_back(ring_[(ring_start_+offset+i)%kRingCapacity]);
    next=newest;
}

} // namespace board_xevious
