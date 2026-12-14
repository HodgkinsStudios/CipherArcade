// Created by Jacob Hodgkins
#include "MappyAudio.h"
#include <algorithm>
namespace board_mappy {namespace{const std::size_t CAP=192000;}
MappyAudio::MappyAudio():ring_(CAP){wave_.fill(0);reset();}
void MappyAudio::reset(){enabled_=false;regs_.fill(0);for(auto&v:voices_){v.frequency=v.counter=0;v.waveform=v.volume=0;}waveReady_=false;cycleRem_=0;generated_=base_=0;start_=count_=0;}
void MappyAudio::setWaveformPROM(const std::vector<u8>&p){wave_.fill(0);for(std::size_t i=0;i<p.size()&&i<256;++i)wave_[i]=s8(int(p[i]&15)-8);waveReady_=p.size()>=256;}
void MappyAudio::rebuild(int ch){MappyVoice&v=voices_[ch];v.volume=regs_[ch*8+3]&15;v.frequency=u32(regs_[ch*8+4])|(u32(regs_[ch*8+5])<<8)|(u32(regs_[ch*8+6]&15)<<16);v.waveform=(regs_[ch*8+6]>>4)&7;}
void MappyAudio::writeRegister(u8 i,u8 v){i&=63;regs_[i]=v;int ch=i>>3;if((i&7)==2){voices_[ch].counter=(voices_[ch].counter&0x3ffffu)|((u32(v)&0x1f)<<18);}rebuild(ch);}
s16 MappyAudio::sample(){if(!enabled_||!waveReady_)return 0;int mix=0;for(auto&v:voices_){if(v.volume){unsigned pos=(v.counter>>18)&31;mix+=int(wave_[(unsigned(v.waveform)<<5)|pos])*int(v.volume);v.counter+=v.frequency;}}int x=(mix*32768)/(128*8);if(x>32767)x=32767;if(x<-32768)x=-32768;return s16(x);}
void MappyAudio::append(s16 s){if(count_==CAP){start_=(start_+4096)%CAP;count_-=4096;base_+=4096;}ring_[(start_+count_)%CAP]=s;++count_;}
void MappyAudio::tick(int c){if(c<=0)return;unsigned t=cycleRem_+unsigned(c);unsigned n=t/8;cycleRem_=t%8;while(n--){append(sample());++generated_;}}
void MappyAudio::copySamplesSince(u64 idx,std::vector<s16>&out,u64&next)const{out.clear();u64 newest=base_+count_;if(idx<base_)idx=base_;if(idx>newest)idx=newest;std::size_t off=std::size_t(idx-base_),n=count_-off;out.reserve(n);for(std::size_t i=0;i<n;++i)out.push_back(ring_[(start_+off+i)%CAP]);next=newest;}
}

namespace board_mappy {
MappyAudioCoreStateSnapshot MappyAudio::captureCoreState() const {
    MappyAudioCoreStateSnapshot s;
    s.enabled = enabled_;
    s.registers = regs_;
    s.voices = voices_;
    s.cycle_remainder = cycleRem_;
    s.samples_generated = generated_;
    return s;
}

void MappyAudio::restoreCoreState(const MappyAudioCoreStateSnapshot& s) {
    enabled_ = s.enabled;
    regs_ = s.registers;
    voices_ = s.voices;
    cycleRem_ = s.cycle_remainder;
    generated_ = s.samples_generated;
    // Host-side captured samples are not emulated hardware state. Reset the
    // capture cursor after a timeline jump so stale audio is never replayed.
    base_ = generated_;
    start_ = count_ = 0;
}

MappyAudioStateSnapshot MappyAudio::captureState() const {
    MappyAudioStateSnapshot s;
    s.enabled = enabled_;
    s.registers = regs_;
    s.voices = voices_;
    s.cycle_remainder = cycleRem_;
    s.samples_generated = generated_;
    s.captured_sample_base_index = base_;
    s.samples.reserve(count_);
    for (std::size_t i = 0; i < count_; ++i)
        s.samples.push_back(ring_[(start_ + i) % ring_.size()]);
    return s;
}

void MappyAudio::restoreState(const MappyAudioStateSnapshot& s) {
    enabled_ = s.enabled;
    regs_ = s.registers;
    voices_ = s.voices;
    cycleRem_ = s.cycle_remainder;
    generated_ = s.samples_generated;
    base_ = s.captured_sample_base_index;
    start_ = count_ = 0;
    const std::size_t cap = ring_.size();
    const std::size_t n = s.samples.size() < cap ? s.samples.size() : cap;
    const std::size_t begin = s.samples.size() - n;
    for (std::size_t i = 0; i < n; ++i) ring_[i] = s.samples[begin + i];
    count_ = n;
    if (s.samples.size() > cap) base_ += (s.samples.size() - cap);
}
} // namespace board_mappy
