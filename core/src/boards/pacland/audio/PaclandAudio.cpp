#include "PaclandAudio.h"
#include <algorithm>
#include <cstring>

namespace board_pacland {

static const std::size_t kCapture = 192000;
static const int kFracBits = 18; // CUS30 24 kHz clock expanded to 192 kHz internally.

PaclandAudio::PaclandAudio() : cycle_remainder_(0), ring_(kCapture), ring_start_(0), ring_count_(0),
    samples_generated_(0), sample_base_(0) { reset(); }

void PaclandAudio::reset() {
    shared_.fill(0); regs_.fill(0);
    for (std::size_t i=0;i<voices_.size();++i) {
        Voice& v=voices_[i];
        v.frequency=0; v.counter=0; v.volume=0; v.waveform=0; v.noise=false;
        v.noise_seed=1; v.noise_counter=0; v.noise_state=0; v.noise_hold=0;
    }
    cycle_remainder_=0; ring_start_=ring_count_=0; samples_generated_=sample_base_=0;
}

u8 PaclandAudio::readShared(u16 offset) {
    offset &= 0x03ff;
    if (offset >= 0x100 && offset < 0x140) {
        const unsigned reg=offset-0x100;
        const unsigned ch=reg>>3;
        if (ch<8 && (reg&7)==5) return static_cast<u8>((voices_[ch].counter >> kFracBits) & 0x1f);
        return regs_[reg];
    }
    return shared_[offset];
}

void PaclandAudio::writeShared(u16 offset, u8 data) {
    offset &= 0x03ff;
    shared_[offset]=data;
    if (offset >= 0x100 && offset < 0x140) updateRegister(offset-0x100,data);
}

void PaclandAudio::updateRegister(unsigned reg, u8 data) {
    if (reg>=0x40 || regs_[reg]==data) return;
    regs_[reg]=data;
    unsigned ch=reg>>3;
    Voice& v=voices_[ch];
    switch(reg&7) {
        case 0: v.volume=data&0x0f; break;
        case 1:
        case 2:
        case 3:
            v.waveform=(regs_[ch*8+1]>>4)&0x0f;
            v.frequency=((u32)(regs_[ch*8+1]&0x0f)<<16)|((u32)regs_[ch*8+2]<<8)|regs_[ch*8+3];
            break;
        case 4:
            // CUS30 bit 7 controls noise on the *next* channel.
            voices_[(ch+1)&7].noise=(data&0x80)!=0;
            break;
        default: break;
    }
}

int PaclandAudio::waveSample(const Voice& v) const {
    const unsigned pos=(v.counter>>kFracBits)&0x1f;
    const unsigned packed=(v.waveform<<5)|pos;
    const u8 b=shared_[(packed>>1)&0xff];
    const unsigned nib=(pos&1)?(b&0x0f):(b>>4);
    return (int)nib-8;
}

int PaclandAudio::noiseSample(Voice& v) {
    const int out=v.noise_state?7:-7;
    if (v.noise_hold>0) { --v.noise_hold; return out; }
    v.noise_hold=4; // 1 << (18-16), matching the reference CUS30 core.
    v.noise_counter += (v.frequency & 0xffu) << 4;
    int count=(int)(v.noise_counter>>12);
    v.noise_counter &= 0xfff;
    while(count-->0) {
        if ((v.noise_seed+1)&2) v.noise_state^=1;
        if (v.noise_seed&1) v.noise_seed^=0x28000;
        v.noise_seed>>=1;
    }
    return out;
}

s16 PaclandAudio::renderSample() {
    int mix=0;
    for (std::size_t i=0;i<voices_.size();++i) {
        Voice& v=voices_[i];
        if (!v.volume) continue;
        const int s=v.noise?noiseSample(v):waveSample(v);
        // CUS30 noise uses 7*(volume>>1), while wavetable voices use the
        // full 4-bit volume.  This is an intentional hardware asymmetry.
        mix += s*(int)(v.noise?(v.volume>>1):v.volume);
        if (!v.noise) v.counter += v.frequency;
    }
    // Eight voices * +/-8 * 15 = +/-960. Scale comfortably into s16.
    mix*=32;
    if (mix>32767) mix=32767; else if (mix<-32768) mix=-32768;
    return (s16)mix;
}

void PaclandAudio::appendSample(s16 s) {
    if (ring_count_<ring_.size()) {
        std::size_t pos=ring_start_+ring_count_; if(pos>=ring_.size())pos-=ring_.size();
        ring_[pos]=s; ++ring_count_;
    } else {
        ring_[ring_start_]=s; if(++ring_start_==ring_.size())ring_start_=0; ++sample_base_;
    }
    ++samples_generated_;
}

void PaclandAudio::tickMainCycles(int cycles) {
    cycle_remainder_ += cycles;
    while(cycle_remainder_>=8) { cycle_remainder_-=8; appendSample(renderSample()); }
}

void PaclandAudio::copySamplesSince(u64 absoluteIndex, std::vector<s16>& out, u64& nextIndex) const {
    out.clear();
    if (absoluteIndex<sample_base_) absoluteIndex=sample_base_;
    if (absoluteIndex>samples_generated_) absoluteIndex=samples_generated_;
    const std::size_t n=(std::size_t)(samples_generated_-absoluteIndex);
    out.resize(n);
    if(n){
        std::size_t first=ring_start_+(std::size_t)(absoluteIndex-sample_base_);
        if(first>=ring_.size())first-=ring_.size();
        const std::size_t firstCount=std::min(n,ring_.size()-first);
        std::copy(ring_.begin()+first,ring_.begin()+first+firstCount,out.begin());
        if(firstCount<n)std::copy(ring_.begin(),ring_.begin()+(n-firstCount),out.begin()+firstCount);
    }
    nextIndex=samples_generated_;
}

} // namespace board_pacland
