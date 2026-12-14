#include "SpaceInvadersAudio.h"
#include "../core/Timing.h"
#include <algorithm>
#include <cmath>
namespace invemu {
namespace {
const double PI=3.14159265358979323846;
const u64 NoiseClockHz=7515ULL;

inline double clampUnit(double v){ return v<-1.0?-1.0:(v>1.0?1.0:v); }
}

SpaceInvadersAudio::SpaceInvadersAudio():ring_(RingSize){ reset(); }

void SpaceInvadersAudio::reset(){
    port3_=port5_=0;
    master_sound_enabled_=false;
    ufo_on_=bonus_on_=saucer_hit_on_=false;
    fleet_data_=0;
    ufo_phase_=ufo_lfo_phase_=0.0;
    bonus_phase_fast_=bonus_phase_slow_=0.0;
    saucer_hit_phase_=saucer_hit_env_=0.0;
    fleet_phase_=fleet_filter1_=fleet_filter2_=0.0;
    fleet_frequency_=0.0;
    fleet_duty_=0.5;
    noise_lfsr_=0x1ffffu;
    noise_clock_accum_=0;
    shot_=OneShot();
    explosion_=OneShot();
    invader_hit_=OneShot();
    ring_start_=ring_count_=0;
    ring_base_=samples_generated_=sample_clock_accum_=0;
}

void SpaceInvadersAudio::trigger(OneShot& s,double sec,double freq){
    s.total=s.remaining=std::max(1,int(sec*double(SpaceInvadersTiming::AudioSampleRateHz)));
    s.phase=0.0;
    s.freq=freq;
}

void SpaceInvadersAudio::writePort3(u8 v){
    const u8 rise=u8(v&~port3_);
    ufo_on_=(v&0x01)!=0;
    if(rise&0x02) trigger(shot_,0.18,1050.0);
    if(rise&0x04) trigger(explosion_,0.55,90.0);
    if(rise&0x08) trigger(invader_hit_,0.13,520.0);
    bonus_on_=(v&0x10)!=0;
    // On the original sound board D5 globally mutes/unmutes the mixed output.
    // The underlying oscillator/envelope state continues to run while muted.
    master_sound_enabled_=(v&0x20)!=0;
    port3_=v;
}

void SpaceInvadersAudio::writePort5(u8 v){
    const u8 new_fleet=u8(v&0x0f);
    if(new_fleet!=fleet_data_){
        fleet_data_=new_fleet;
        if(fleet_data_){
            static const double r[4]={40000.0,68000.0,82000.0,100000.0};
            double conductance=0.0;
            for(int i=0;i<4;++i) if(fleet_data_&(1u<<i)) conductance+=1.0/r[i];
            const double r1=1.0/conductance;
            const double r2=75000.0;
            const double c=0.1e-6;
            fleet_frequency_=1.44/((r1+2.0*r2)*c);
            fleet_duty_=(r1+r2)/(r1+2.0*r2);
        }else{
            fleet_frequency_=0.0;
            fleet_duty_=0.5;
        }
    }
    saucer_hit_on_=(v&0x10)!=0;
    port5_=v;
}

void SpaceInvadersAudio::append(s16 s){
    if(ring_count_==RingSize){
        const std::size_t drop=4096;
        ring_start_=(ring_start_+drop)%RingSize;
        ring_count_-=drop;
        ring_base_+=drop;
    }
    const std::size_t p=(ring_start_+ring_count_)%RingSize;
    ring_[p]=s;
    ++ring_count_;
    ++samples_generated_;
}

double SpaceInvadersAudio::nextNoise(){
    // The discrete board uses a 17-bit LFSR.  Clock it at the measured 7515 Hz
    // instead of producing a fresh PRNG value for every host sample.
    noise_clock_accum_+=NoiseClockHz;
    while(noise_clock_accum_>=SpaceInvadersTiming::AudioSampleRateHz){
        noise_clock_accum_-=SpaceInvadersTiming::AudioSampleRateHz;
        const u32 feedback=((noise_lfsr_>>4)^(noise_lfsr_>>16))&1u;
        noise_lfsr_=((noise_lfsr_<<1)|feedback)&0x1ffffu;
        if(noise_lfsr_==0) noise_lfsr_=0x1ffffu;
    }
    return (noise_lfsr_&(1u<<12))?1.0:-1.0;
}

double SpaceInvadersAudio::fleetSample(double sr){
    // Midway M051-00739 fleet network: four selectable resistors feed a 555
    // with R2=75k and C=.1uF, followed by 100R/4.7uF and 200R/10uF RC stages.
    // Treat simultaneous bits as the parallel resistor network used by the
    // component-adder circuit; the game normally drives one fleet code at once.
    double raw=0.0;
    if(fleet_data_){
        fleet_phase_+=fleet_frequency_/sr;
        fleet_phase_-=std::floor(fleet_phase_);
        raw=(fleet_phase_<fleet_duty_)?1.0:-1.0;
    }

    // These filter coefficients are constant because the emulated audio clock
    // is fixed at 192 kHz.  Compute them once rather than two exp() calls for
    // every generated sample (~384k expensive transcendentals per second).
    static const double a1=1.0-std::exp(-1.0/(100.0*4.7e-6*double(SpaceInvadersTiming::AudioSampleRateHz)));
    static const double a2=1.0-std::exp(-1.0/(200.0*10.0e-6*double(SpaceInvadersTiming::AudioSampleRateHz)));
    fleet_filter1_+=a1*(raw-fleet_filter1_);
    fleet_filter2_+=a2*(fleet_filter1_-fleet_filter2_);
    return fleet_filter2_;
}

s16 SpaceInvadersAudio::generateSample(){
    const double sr=double(SpaceInvadersTiming::AudioSampleRateHz);
    double mix=0.0;
    const double noise=nextNoise();
    auto env=[](const OneShot& s)->double { return s.total?double(s.remaining)/double(s.total):0.0; };

    // SN76477 saucer source.  This remains a compact behavioral model, but is
    // level-controlled like the actual enable input and continuously advances.
    if(ufo_on_){
        ufo_lfo_phase_+=2.0*PI*3.4/sr;
        if(ufo_lfo_phase_>2.0*PI) ufo_lfo_phase_-=2.0*PI;
        const double f=105.0+22.0*std::sin(ufo_lfo_phase_);
        ufo_phase_+=2.0*PI*f/sr;
        if(ufo_phase_>2.0*PI) ufo_phase_-=2.0*PI;
        mix+=0.20*((std::sin(ufo_phase_)>=0.0)?1.0:-1.0);
    }

    if(shot_.remaining>0){
        const double e=env(shot_);
        const double f=450.0+900.0*e;
        shot_.phase+=2.0*PI*f/sr;
        mix+=0.28*e*(0.70*std::sin(shot_.phase)+0.30*noise);
        --shot_.remaining;
    }
    if(explosion_.remaining>0){
        const double e=env(explosion_);
        explosion_.phase+=2.0*PI*(55.0+100.0*e)/sr;
        mix+=0.40*e*(0.78*noise+0.22*std::sin(explosion_.phase));
        --explosion_.remaining;
    }
    if(invader_hit_.remaining>0){
        const double e=env(invader_hit_);
        invader_hit_.phase+=2.0*PI*(invader_hit_.freq+220.0*e)/sr;
        mix+=0.28*e*((std::sin(invader_hit_.phase)>0.0)?1.0:-1.0);
        --invader_hit_.remaining;
    }

    // Bonus missile base is a level-controlled 555 (~7.4 Hz) gating a 480 Hz
    // square wave, matching the topology of the discrete board rather than an
    // arbitrary fixed-duration one-shot.
    if(bonus_on_){
        const double slowF=1.44/((100000.0+2.0*47000.0)*1.0e-6);
        bonus_phase_slow_+=slowF/sr;
        bonus_phase_fast_+=480.0/sr;
        bonus_phase_slow_-=std::floor(bonus_phase_slow_);
        bonus_phase_fast_-=std::floor(bonus_phase_fast_);
        if(bonus_phase_slow_<0.75 && bonus_phase_fast_<0.5) mix+=0.22;
    }

    mix+=0.34*fleetSample(sr);

    // Saucer-hit enable is level driven on P2 bit 4.  Give the behavioral VCO
    // a fast charge / slower discharge envelope instead of imposing a fixed
    // one-shot duration unrelated to the ROM's line state.
    const double target=saucer_hit_on_?1.0:0.0;
    const double envRate=saucer_hit_on_?0.0060:0.0015;
    saucer_hit_env_+=(target-saucer_hit_env_)*envRate;
    if(saucer_hit_env_>1.0e-5){
        const double f=185.0+180.0*saucer_hit_env_;
        saucer_hit_phase_+=2.0*PI*f/sr;
        if(saucer_hit_phase_>2.0*PI) saucer_hit_phase_-=2.0*PI;
        mix+=0.34*saucer_hit_env_*(0.62*std::sin(saucer_hit_phase_)+0.38*noise);
    }

    if(!master_sound_enabled_) mix=0.0;
    const int out=int(clampUnit(mix)*12000.0);
    return s16(std::max(-32768,std::min(32767,out)));
}

void SpaceInvadersAudio::tick(int cycles){
    if(cycles<=0) return;
    sample_clock_accum_+=u64(cycles)*SpaceInvadersTiming::AudioSampleRateHz;
    while(sample_clock_accum_>=SpaceInvadersTiming::CpuClockHz){
        sample_clock_accum_-=SpaceInvadersTiming::CpuClockHz;
        append(generateSample());
    }
}

void SpaceInvadersAudio::copySamplesSince(u64 idx,std::vector<s16>& out,u64& next) const {
    out.clear();
    const u64 oldest=ring_base_,newest=ring_base_+ring_count_;
    const u64 start=idx<oldest?oldest:(idx>newest?newest:idx);
    const std::size_t off=std::size_t(start-oldest),wanted=ring_count_-off;
    out.reserve(wanted);
    for(std::size_t i=0;i<wanted;++i) out.push_back(ring_[(ring_start_+off+i)%RingSize]);
    next=newest;
}
}
