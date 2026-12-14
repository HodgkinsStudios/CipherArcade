// Created by Jacob Hodgkins
#include "MillipedeAudio.h"
#include "../core/Timing.h"
#include <algorithm>

namespace board_millipede {
MillipedeAudio::MillipedeAudio():generated_(0),base_(0),rate_accum_(0),decim_sum_(0),decim_count_(0),ring_(48000),start_(0),count_(0){reset();}
void MillipedeAudio::reset(){pokey_[0].reset();pokey_[1].reset();generated_=base_=rate_accum_=0;decim_sum_=0;decim_count_=0;start_=count_=0;}
void MillipedeAudio::append(s16 s){
    if(ring_.empty())return;
    if(count_<ring_.size()){ring_[(start_+count_)%ring_.size()]=s;++count_;}
    else{ring_[start_]=s;start_=(start_+1)%ring_.size();++base_;}
    ++generated_;
}
void MillipedeAudio::tick(int cpuCycles){
    if(cpuCycles<=0)return;
    // Both POKEYs still advance on every physical 1.512 MHz board clock. For
    // host audio, retain the exact Pass-2 192 kHz sampling phase internally,
    // but fold each four consecutive samples through the same deterministic
    // 4:1 box filter that the ALSA backend previously performed. Only the
    // resulting 48 kHz stream is stored/copy-submitted, eliminating 75% of
    // ring-buffer traffic without changing POKEY timing or the speaker signal.
    for(int i=0;i<cpuCycles;++i){
        pokey_[0].tickOne();
        pokey_[1].tickOne();
        rate_accum_+=IntermediateRate;
        if(rate_accum_>=MillipedeTiming::CpuClockHz){
            rate_accum_-=MillipedeTiming::CpuClockHz;
            s32 v=pokey_[0].sample192k()+pokey_[1].sample192k();
            v=std::max<s32>(-32768,std::min<s32>(32767,v));
            decim_sum_+=v;
            if(++decim_count_==4){
                s32 out=decim_sum_;
                out=out>=0?(out+2)/4:(out-2)/4;
                out=std::max<s32>(-32768,std::min<s32>(32767,out));
                append(static_cast<s16>(out));
                decim_sum_=0;
                decim_count_=0;
            }
        }
    }
}
void MillipedeAudio::copySamplesSince(u64 absoluteIndex,std::vector<s16>& out,u64& nextIndex)const{
    out.clear();
    u64 begin=absoluteIndex<base_?base_:absoluteIndex;
    const u64 end=base_+count_;
    if(begin>end)begin=end;
    out.reserve(static_cast<std::size_t>(end-begin));
    for(u64 i=begin;i<end;++i){const std::size_t rel=static_cast<std::size_t>(i-base_);out.push_back(ring_[(start_+rel)%ring_.size()]);}
    nextIndex=end;
}
}
