#include "PokeyAudio.h"
#include "../core/Timing.h"
#include <algorithm>
#include <cstring>

namespace board_missilecommand {
namespace {
const u8 AUDCTL_POLY9 = 0x80;
const u8 AUDCTL_CH1_HI = 0x40;
const u8 AUDCTL_CH3_HI = 0x20;
const u8 AUDCTL_CH12_JOIN = 0x10;
const u8 AUDCTL_CH34_JOIN = 0x08;
const u8 AUDCTL_CH1_FILTER = 0x04;
const u8 AUDCTL_CH2_FILTER = 0x02;
const u8 AUDCTL_CLOCK15 = 0x01;
const u8 AUDC_NOTPOLY5 = 0x80;
const u8 AUDC_POLY4 = 0x40;
const u8 AUDC_PURE = 0x20;
const u8 AUDC_VOLUME_ONLY = 0x10;
}

PokeyAudio::PokeyAudio() { reset(); }
void PokeyAudio::reset() {
    regs_.fill(0); allpot_=0xff;
    for (int i=0;i<4;++i) { ch_[i].counter=1; ch_[i].output=false; }
    poly4_=0x0f; poly5_=0x1f; poly9_=0x1ff; poly17_=0x1ffff;
    updateDivisors();
    sample_phase_=0; samples_generated_=0; base_index_=0; sample_head_=0; samples_.clear();
    if(samples_.capacity()<200000) samples_.reserve(200000);
}

int PokeyAudio::computeDivisor(int c) const {
    const u8 audctl=regs_[8];
    const int base=(audctl&AUDCTL_CLOCK15)?114:28;
    if (c==1 && (audctl&AUDCTL_CH12_JOIN)) {
        int value=(static_cast<int>(regs_[2])<<8)|regs_[0];
        int tick=(audctl&AUDCTL_CH1_HI)?1:base;
        return std::max(1,(value+1)*tick);
    }
    if (c==3 && (audctl&AUDCTL_CH34_JOIN)) {
        int value=(static_cast<int>(regs_[6])<<8)|regs_[4];
        int tick=(audctl&AUDCTL_CH3_HI)?1:base;
        return std::max(1,(value+1)*tick);
    }
    if ((c==0 && (audctl&AUDCTL_CH1_HI)) || (c==2 && (audctl&AUDCTL_CH3_HI)))
        return std::max(1,static_cast<int>(regs_[c*2])+4);
    return std::max(1,(static_cast<int>(regs_[c*2])+1)*base);
}

void PokeyAudio::updateDivisors() {
    for(int c=0;c<4;++c) divisors_[c]=computeDivisor(c);
}

void PokeyAudio::clockPolys() {
    // Maximal-length Fibonacci LFSRs; exact phase is deterministic and the tap
    // periods match POKEY's 4/5/9/17-bit polynomial sources.
    u32 fb=((poly4_>>0)^(poly4_>>1))&1; poly4_=((poly4_>>1)|(fb<<3))&0x0f; if(!poly4_)poly4_=0x0f;
    fb=((poly5_>>0)^(poly5_>>2))&1; poly5_=((poly5_>>1)|(fb<<4))&0x1f; if(!poly5_)poly5_=0x1f;
    fb=((poly9_>>0)^(poly9_>>4))&1; poly9_=((poly9_>>1)|(fb<<8))&0x1ff; if(!poly9_)poly9_=0x1ff;
    fb=((poly17_>>0)^(poly17_>>5))&1; poly17_=((poly17_>>1)|(fb<<16))&0x1ffff; if(!poly17_)poly17_=0x1ffff;
}

void PokeyAudio::channelEvent(int c) {
    const u8 ctrl=regs_[c*2+1];
    if (ctrl&AUDC_VOLUME_ONLY) { ch_[c].output=true; return; }
    bool gate=(ctrl&AUDC_NOTPOLY5) || ((poly5_&1)!=0);
    if (!gate) return;
    if (ctrl&AUDC_PURE) ch_[c].output=!ch_[c].output;
    else if (ctrl&AUDC_POLY4) ch_[c].output=(poly4_&1)!=0;
    else ch_[c].output=((regs_[8]&AUDCTL_POLY9)?poly9_:poly17_)&1;
}

s16 PokeyAudio::mixSample() const {
    int mix=0;
    for(int c=0;c<4;++c) {
        int vol=regs_[c*2+1]&0x0f;
        if (!vol) continue;
        bool on=(regs_[c*2+1]&AUDC_VOLUME_ONLY)?true:ch_[c].output;
        mix += on ? vol : -vol;
    }
    // 4*15 maps conservatively below clipping; analog output is centered later by AC coupling.
    mix*=430;
    return static_cast<s16>(std::max(-32768,std::min(32767,mix)));
}

void PokeyAudio::appendSample(s16 s) {
    samples_.push_back(s);
    ++samples_generated_;

    // Keep roughly one second of deterministic source audio for consumers.
    // Advance a logical head instead of memmoving almost the whole vector every
    // 4096 samples; compact only occasionally. This matters in unthrottled
    // benchmark/headless execution while changing no generated samples.
    const std::size_t maxActive=192000;
    const std::size_t trimChunk=4096;
    const std::size_t active=samples_.size()-sample_head_;
    if(active>maxActive+trimChunk) {
        sample_head_+=trimChunk;
        base_index_+=trimChunk;
    }
    if(sample_head_>=262144 && sample_head_*2>=samples_.size()) {
        samples_.erase(samples_.begin(),samples_.begin()+static_cast<std::ptrdiff_t>(sample_head_));
        sample_head_=0;
    }
}

void PokeyAudio::tickPokeyClocks(int clocks) {
    for(int n=0;n<clocks;++n) {
        clockPolys();
        const u8 audctl=regs_[8];
        for(int c=0;c<4;++c) {
            // In 16-bit joined mode channel 1/3 supplies the effective output clock;
            // leave the low channel muted as a divider component.
            if ((c==0&&(audctl&AUDCTL_CH12_JOIN)) || (c==2&&(audctl&AUDCTL_CH34_JOIN))) continue;
            if(--ch_[c].counter<=0) { ch_[c].counter=divisors_[c]; channelEvent(c); }
        }
        if ((audctl&AUDCTL_CH1_FILTER) && ch_[2].counter==divisors_[2]) ch_[0].output=false;
        if ((audctl&AUDCTL_CH2_FILTER) && ch_[3].counter==divisors_[3]) ch_[1].output=false;

        sample_phase_ += 192000u;
        if(sample_phase_>=MissileTiming::PokeyClockHz) {
            sample_phase_-=MissileTiming::PokeyClockHz;
            appendSample(mixSample());
        }
    }
}

u8 PokeyAudio::read(u8 reg) {
    reg&=0x0f;
    if(reg<=7) return 0xff; // paddle inputs unused on Missile Command
    if(reg==8) return allpot_;
    if(reg==10) return static_cast<u8>((poly17_^ (poly17_>>8))&0xff); // RANDOM
    if(reg==14) return 0xff; // IRQST, no serial/keyboard interrupts used
    if(reg==15) return 0xff; // SKSTAT
    return 0xff;
}

void PokeyAudio::write(u8 reg,u8 v) {
    reg&=0x0f; regs_[reg]=v;
    if(reg<=8) {
        updateDivisors();
        for(int c=0;c<4;++c) ch_[c].counter=std::min(ch_[c].counter,divisors_[c]);
    } else if(reg==9) { // STIMER reloads audio timers
        for(int c=0;c<4;++c) { ch_[c].counter=divisors_[c]; ch_[c].output=false; }
    } else if(reg==15 && (v&3)==0) {
        // SKCTL reset state also resets polynomial/random generators.
        poly4_=0x0f;poly5_=0x1f;poly9_=0x1ff;poly17_=0x1ffff;
    }
}

void PokeyAudio::copySamplesSince(u64 absolute,std::vector<s16>& out,u64& next) const {
    out.clear();
    const u64 start=absolute<base_index_?base_index_:absolute;
    const std::size_t active=samples_.size()-sample_head_;
    const u64 end=base_index_+static_cast<u64>(active);
    if(start<end) {
        const std::size_t offset=sample_head_+static_cast<std::size_t>(start-base_index_);
        out.assign(samples_.begin()+static_cast<std::ptrdiff_t>(offset),samples_.end());
    }
    next=end;
}

} // namespace board_missilecommand
