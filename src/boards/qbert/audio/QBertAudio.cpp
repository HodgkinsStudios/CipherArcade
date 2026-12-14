// Created by Jacob Hodgkins

#include "QBertAudio.h"
#include "../core/Timing.h"
#include <algorithm>

namespace board_qbert {
namespace {
// SC-01/SC-01-A nominal phone durations (milliseconds), used only for the
// model-driven waveform timing. The external board command/AR/NMI behavior is
// still driven by the emulated 6502/6532 path.
static const unsigned short kPhoneDurationMs[64]={
 59,71,121,47,47,71,103,90,71,55,80,121,103,80,71,71,
 71,121,71,146,121,146,103,185,103,80,47,71,71,103,55,90,
 185,65,80,47,250,103,185,185,185,103,71,90,185,80,185,103,
 90,71,103,185,80,121,59,90,80,71,146,185,121,250,185,47
};
}

QBertAudio::QBertAudio(){rom_.fill(0xff);cpu_.connectBus(this);reset();}
void QBertAudio::setSoundROM(const std::array<u8,0x1000>& rom){rom_=rom;cpu_.reset();}
void QBertAudio::reset(){samples_.clear();base_cursor_=0;sample_phase_=0;sound_phase_=0;sound_cycle_debt_=0;last_command_=0;dac_=0x80;knocker_age_=0;noise_=0x12345678u;riot_ram_.fill(0);pa_in_=0xff;pa_out_=0;pa_ddr_=0;pb_out_=0;pb_ddr_=0;pa7_prev_=true;edge_positive_=false;edge_irq_enable_=false;edge_irq_=false;timer_irq_enable_=false;timer_irq_=false;timer_shift_=10;timer_count_=256LL<<10;timer_spinning_=false;cycles_since_timeout_=-1;speech_ready_=true;speech_samples_left_=0;speech_phase_=0;speech_freq_=400;speech_noise_mix_=0;speech_clock_hz_=422000;cpu_.reset();updateRiotIRQ();}

void QBertAudio::updateRiotIRQ(){cpu_.setIRQ((edge_irq_&&edge_irq_enable_)||(timer_irq_&&timer_irq_enable_));}
void QBertAudio::writeCommand(u8 c){
    last_command_=c;const u8 old=pa_in_;const u8 pa05=static_cast<u8>(~c)&0x3f;const u8 pa7=(c&0x0f)!=0x0f?0x80:0x00;
    pa_in_=static_cast<u8>((pa_in_&~0xbf)|(pa05|pa7));const bool old7=(old&0x80)!=0,new7=(pa_in_&0x80)!=0;
    if(old7!=new7 && ((edge_positive_&&new7)||(!edge_positive_&&!new7))){edge_irq_=true;updateRiotIRQ();}pa7_prev_=new7;
}
void QBertAudio::triggerKnocker(){knocker_age_=SourceRate/18;}

u8 QBertAudio::riotRead(u8 r){
    r&=0x1f;const u8 low=static_cast<u8>(r&7);
    // MOS6532 port registers mirror every 8 bytes across the 0x20-byte I/O page.
    if(low==0)return static_cast<u8>((pa_out_&pa_ddr_)|(pa_in_&~pa_ddr_));
    if(low==1)return pa_ddr_;
    if(low==2){const u8 in=static_cast<u8>(0x7f|(speech_ready_?0x80:0));return static_cast<u8>((pb_out_&pb_ddr_)|(in&~pb_ddr_));}
    if(low==3)return pb_ddr_;
    // IRQ flags: 05/07/0d/0f/15/17/1d/1f. Reading clears edge IRQ only.
    if((r&0x05)==0x05){const u8 v=static_cast<u8>((edge_irq_?0x40:0)|(timer_irq_?0x80:0));edge_irq_=false;updateRiotIRQ();return v;}
    // Timer: off reads 04/06/14/16, on reads 0c/0e/1c/1e.
    if(low==4||low==6){
        const int shift=timer_spinning_?0:timer_shift_;const s64 remain=std::max<s64>(1,timer_count_);
        s64 val=remain>>shift;if(shift==0 || (remain&((1LL<<shift)-1))==0)--val;
        const u8 result=static_cast<u8>(val);
        // Hardware does not clear a timer IRQ if read on the exact timeout edge.
        if(cycles_since_timeout_>2){timer_irq_=false;if(timer_spinning_){timer_count_=1+(static_cast<s64>(result)<<timer_shift_);timer_spinning_=false;cycles_since_timeout_=-1;}}
        timer_irq_enable_=(r&0x08)!=0;updateRiotIRQ();return result;
    }
    return 0xff;
}

void QBertAudio::riotWrite(u8 r,u8 v){
    r&=0x1f;const u8 low=static_cast<u8>(r&7);
    if(low==0){pa_out_=v;return;}if(low==1){pa_ddr_=v;return;}if(low==2){pb_out_=v;return;}if(low==3){pb_ddr_=v;return;}
    if((r>=0x14&&r<=0x17)||(r>=0x1c&&r<=0x1f)){static const int shifts[4]={0,3,6,10};timer_shift_=shifts[r&3];timer_count_=1+(static_cast<s64>(v)<<timer_shift_);timer_spinning_=false;cycles_since_timeout_=-1;timer_irq_=false;timer_irq_enable_=(r&0x08)!=0;updateRiotIRQ();return;}
    if((r>=0x04&&r<=0x07)||(r>=0x0c&&r<=0x0f)){edge_positive_=(r&1)!=0;edge_irq_enable_=(r&2)!=0;updateRiotIRQ();return;}
}

void QBertAudio::riotAdvance(int cycles){
    if(cycles<=0)return;
    if(cycles_since_timeout_>=0)cycles_since_timeout_+=cycles;
    timer_count_-=cycles;
    while(timer_count_<=0){if(!timer_spinning_){timer_irq_=true;timer_spinning_=true;cycles_since_timeout_=0;updateRiotIRQ();timer_count_+=256;}else timer_count_+=256;}
}

u8 QBertAudio::m6502Read(u16 address){u16 a=address&0x7fff;if(a<0x1000){if(a&0x0200)return riotRead(static_cast<u8>(a&0x1f));return riot_ram_[a&0x7f];}if(a>=0x6000){if(a>=0x7000)return rom_[a-0x7000];return 0xff;}return 0xff;}
void QBertAudio::speechDataWrite(u8 d){
    const unsigned phone=(~d)&0x3f,inf=(d>>6)&3;
    // Keep a deterministic model where the exact internal SC-01-A mask ROM is
    // unavailable. Duration is phone-specific and tracks the programmed clock.
    const int nominalClock=720000;const int safeClock=std::max(100000,speech_clock_hz_);
    speech_samples_left_=static_cast<int>((static_cast<long long>(SourceRate)*kPhoneDurationMs[phone]*nominalClock)/(1000LL*safeClock));
    speech_samples_left_=std::max(SourceRate/1000,speech_samples_left_);
    // Stable phone-dependent excitation; vowel-like phones lean voiced, fricative
    // groups lean noisy. This is intentionally a waveform approximation, not a
    // substitute ROM dump.
    speech_freq_=105+static_cast<int>(inf)*18+static_cast<int>((phone*23)%95);
    const bool noisy=(phone==7||phone==16||phone==17||phone==18||phone==25||phone==27||phone==29||phone==31||phone==37||phone==42||phone==56||phone==57);
    speech_noise_mix_=noisy?6:1;speech_ready_=false;speech_phase_=0;
}
void QBertAudio::m6502Write(u16 address,u8 value){u16 a=address&0x7fff;if(a<0x1000){if(a&0x0200)riotWrite(static_cast<u8>(a&0x1f),value);else riot_ram_[a&0x7f]=value;return;}if(a>=0x1000&&a<0x2000){dac_=value;return;}if(a>=0x2000&&a<0x3000){speechDataWrite(value);return;}if(a>=0x3000&&a<0x4000){const u8 d=value<0x40?0x40:value;speech_clock_hz_=950000+(static_cast<int>(d)-0xa0)*5500;return;}}

void QBertAudio::runSoundCycles(u64 cycles){s64 remain=static_cast<s64>(cycles)+sound_cycle_debt_;while(remain>0){int c=cpu_.step();riotAdvance(c);remain-=c;}sound_cycle_debt_=remain;}

void QBertAudio::emitSample(){
    s32 v=(static_cast<s32>(dac_)-128)*58;noise_=noise_*1664525u+1013904223u;
    if(knocker_age_>0){const s32 n=static_cast<s32>((noise_>>17)&0x7fff)-16384;v+=(n*knocker_age_)/(SourceRate/11);--knocker_age_;}
    if(speech_samples_left_>0){speech_phase_+=speech_freq_;if(speech_phase_>=SourceRate)speech_phase_-=SourceRate;const s32 voiced=(speech_phase_<SourceRate/2)?2600:-2600;const s32 n=static_cast<s32>((noise_>>18)&0x3fff)-8192;const s32 sp=(voiced*4+n*speech_noise_mix_)/(4+speech_noise_mix_);v+=sp;--speech_samples_left_;if(speech_samples_left_==0){speech_ready_=true;cpu_.pulseNMI();}}
    v=std::max<s32>(-32768,std::min<s32>(32767,v));samples_.push_back(static_cast<s16>(v));if(samples_.size()>SourceRate*3u){const std::size_t n=SourceRate;samples_.erase(samples_.begin(),samples_.begin()+n);base_cursor_+=n;}
}

void QBertAudio::advanceMainCpuCycles(int cycles){sound_phase_+=static_cast<u64>(cycles)*SoundCrystalHz;const u64 soundCycles=sound_phase_/(4ULL*QBertTiming::CpuClockHz);sound_phase_%=(4ULL*QBertTiming::CpuClockHz);if(soundCycles)runSoundCycles(soundCycles);sample_phase_+=static_cast<u64>(cycles)*SourceRate;while(sample_phase_>=static_cast<u64>(QBertTiming::CpuClockHz)){sample_phase_-=QBertTiming::CpuClockHz;emitSample();}}
void QBertAudio::copySamplesSince(u64 cursor,std::vector<s16>& out,u64& next) const{if(cursor<base_cursor_)cursor=base_cursor_;const u64 end=base_cursor_+samples_.size();if(cursor>end)cursor=end;const std::size_t pos=static_cast<std::size_t>(cursor-base_cursor_);out.assign(samples_.begin()+pos,samples_.end());next=end;}

} // namespace board_qbert
