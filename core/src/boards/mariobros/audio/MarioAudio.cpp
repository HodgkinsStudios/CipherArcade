#include "MarioAudio.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace board_mariobros {
namespace {
const std::size_t kCapture = 192000; // one second of native mix history
// M58715 oscillator is 11 MHz and the MCS-48 family divides by 15.
// Relative to the 4 MHz main Z80: (11,000,000/15) / 4,000,000 = 11/60.
const u64 kMcuNumerator = 11;
const u64 kMcuDenominator = 60;
}

MarioAudio::MarioAudio() : ring_(kCapture) { reset(); }

void MarioAudio::setSoundROM(const std::vector<u8>& rom) {
    sound_rom_ = rom;
    mcu_.setExternalROM(&sound_rom_);
}

void MarioAudio::reset() {
    for (std::size_t i=0;i<analog_.size();++i)
        analog_[i]=AnalogVoice{0,0,0,0,0,false};
    tune_latch_=sample_latch1_=sample_latch3_=0;
    death_irq_=false;
    skid_active_=false;
    walk_low_cycles_[0]=walk_low_cycles_[1]=0;
    mcu_phase_=sample_phase_=samples_generated_=capture_base_=0;
    ring_start_=ring_count_=0;
    noise_lfsr_=0x1ffffu;
    dac_filter_=dac_dc_=0;
    mcu_.reset();
    mcu_.setExternalROM(&sound_rom_);
    updateMcuInputs();
}

void MarioAudio::updateMcuInputs() {
    mcu_.setTuneLatch(tune_latch_);
    mcu_.setP1Input(sample_latch1_);
    mcu_.setT0((sample_latch3_ & 0x01) != 0);
    mcu_.setT1((sample_latch3_ & 0x02) != 0);
    mcu_.setIRQ(death_irq_);
}

void MarioAudio::triggerAnalog(int slot,double hz,int amplitude,int ms,int decay,bool noise) {
    if(slot<0||slot>=static_cast<int>(analog_.size())) return;
    AnalogVoice& v=analog_[slot];
    v.phase=0;
    v.increment=static_cast<u32>((hz * 4294967296.0) / static_cast<double>(MarioTiming::AudioSampleRateHz));
    v.amplitude=amplitude;
    v.remaining=(ms*static_cast<int>(MarioTiming::AudioSampleRateHz))/1000;
    v.decay=decay;
    v.noise=noise;
}

void MarioAudio::writeTune(u8 data) {
    tune_latch_=data;
    mcu_.setTuneLatch(data);
}

void MarioAudio::walkPulse(int player) {
    if(player<0||player>1) return;
    // The PCB's /WR pulse is only three main-CPU cycles.  Keep that line
    // timing exact; the compact analogue model below turns the edge into the
    // audible footstep transient.
    walk_low_cycles_[player]=3;
    triggerAnalog(player,player?108.0:96.0,3600,34,5,true);
}

void MarioAudio::sampleTrigger(int index,u8 data) {
    data&=1;
    switch(index) {
        case 0:
            death_irq_ = data != 0;
            mcu_.setIRQ(death_irq_);
            break;
        case 1: case 2: {
            const u8 mask=static_cast<u8>(1u<<(index-1));
            sample_latch3_=static_cast<u8>((sample_latch3_&~mask)|(data?mask:0));
            mcu_.setT0((sample_latch3_&1)!=0);
            mcu_.setT1((sample_latch3_&2)!=0);
            break;
        }
        case 3: case 4: case 5: case 6: {
            const u8 mask=static_cast<u8>(1u<<(index-3));
            sample_latch1_=static_cast<u8>((sample_latch1_&~mask)|(data?mask:0));
            mcu_.setP1Input(sample_latch1_);
            break;
        }
        case 7: {
            const bool next=data!=0;
            if(next && !skid_active_) triggerAnalog(2,205.0,4200,110,4,true);
            skid_active_=next;
            break;
        }
        default: break;
    }
}

void MarioAudio::append(s16 s) {
    if(ring_count_<ring_.size()) {
        ring_[(ring_start_+ring_count_)%ring_.size()]=s;
        ++ring_count_;
    } else {
        ring_[ring_start_]=s;
        ring_start_=(ring_start_+1)%ring_.size();
        ++capture_base_;
    }
    ++samples_generated_;
}

s16 MarioAudio::generateSample() {
    // The digital portion is no longer a guessed note generator: this is the
    // byte written by the original external sound program running on M58715.
    // A small fixed-point reconstruction filter stands in for the cabinet's
    // analogue netlist/output stage (the exact analogue circuit remains the
    // only intentional approximation here).
    const s32 target=(static_cast<s32>(mcu_.dacValue())-128)*128;
    dac_filter_ += (target-dac_filter_)>>2;
    dac_dc_ += (dac_filter_-dac_dc_)>>11;
    s32 mix=(dac_filter_-dac_dc_)*2;

    for(std::size_t i=0;i<analog_.size();++i) {
        AnalogVoice& v=analog_[i];
        if(v.remaining<=0||v.amplitude<=0) continue;
        s32 wave=0;
        if(v.noise) {
            const u32 bit=((noise_lfsr_>>0)^(noise_lfsr_>>3))&1u;
            noise_lfsr_=(noise_lfsr_>>1)|(bit<<16);
            wave=(noise_lfsr_&1)?v.amplitude:-v.amplitude;
        } else {
            wave=(v.phase&0x80000000u)?v.amplitude:-v.amplitude;
            v.phase+=v.increment;
        }
        mix+=wave;
        --v.remaining;
        if(v.decay>0 && (v.remaining&0xff)==0)
            v.amplitude=std::max<s32>(0,v.amplitude-v.decay*16);
    }
    return static_cast<s16>(std::max<s32>(-32768,std::min<s32>(32767,mix)));
}

void MarioAudio::tick(int boardCycles) {
    if(boardCycles<=0) return;

    // Advance the sound MCU at its exact rational clock relationship.
    mcu_phase_ += static_cast<u64>(boardCycles)*kMcuNumerator;
    const int mcuCycles=static_cast<int>(mcu_phase_/kMcuDenominator);
    mcu_phase_%=kMcuDenominator;
    if(mcuCycles) mcu_.runCycles(mcuCycles);

    for(int p=0;p<2;++p) {
        if(walk_low_cycles_[p]>0) {
            walk_low_cycles_[p]-=boardCycles;
            if(walk_low_cycles_[p]<0) walk_low_cycles_[p]=0;
        }
    }

    sample_phase_ += static_cast<u64>(boardCycles)*MarioTiming::AudioSampleRateHz;
    while(sample_phase_>=MarioTiming::CpuClockHz) {
        sample_phase_-=MarioTiming::CpuClockHz;
        append(generateSample());
    }
}

void MarioAudio::copySamplesSince(u64 absoluteIndex,std::vector<s16>& out,u64& nextIndex) const {
    const u64 oldest=capture_base_;
    const u64 newest=capture_base_+ring_count_;
    if(absoluteIndex<oldest) absoluteIndex=oldest;
    if(absoluteIndex>newest) absoluteIndex=newest;
    const std::size_t n=static_cast<std::size_t>(newest-absoluteIndex);
    out.resize(n);
    if(n) {
        const std::size_t off=static_cast<std::size_t>(absoluteIndex-oldest);
        const std::size_t start=(ring_start_+off)%ring_.size();
        const std::size_t first=std::min(n,ring_.size()-start);
        std::memcpy(&out[0],&ring_[start],first*sizeof(s16));
        if(first<n) std::memcpy(&out[first],&ring_[0],(n-first)*sizeof(s16));
    }
    nextIndex=newest;
}

} // namespace board_mariobros
