#include "GalagaAudio.h"
#include "../core/Timing.h"
#include <algorithm>
#include <cmath>

namespace board_galaga {

namespace {
const std::size_t kMaxCapturedSamples = 192000;
const u64 kPrecisionOne = 1ULL << 26;
const u64 kPrecisionMask = kPrecisionOne - 1;
const double kPi = 3.1415926535897932384626433832795;
const int kCyclesPerBit[8] = {19936,29967,49444,89401,168395,327471,645454,1280209};
const u8 kReleaseTable[16][8] = {
 {0,0,0,0,0,0,0,0},{1,0,0,0,0,0,0,0},{2,1,0,0,0,0,0,0},{3,2,1,0,0,0,0,0},
 {4,3,2,1,0,0,0,0},{5,3,2,1,0,0,0,0},{6,4,3,2,1,0,0,0},{7,5,3,2,1,0,0,0},
 {8,6,4,3,2,1,0,0},{9,6,4,3,2,1,0,0},{10,7,5,3,2,1,0,0},{11,7,6,4,3,2,1,0},
 {12,9,6,4,3,2,1,0},{13,9,6,4,3,2,1,0},{14,10,7,5,3,2,1,0},{15,11,8,6,4,3,2,1}
};
inline int swappedNibbles(u8 v){ return ((v&0xf0)>>4)|((v&0x0f)<<4); }
inline double parallel4(double a,double b,double c,double d){ return 1.0/(1.0/a+1.0/b+1.0/c+1.0/d); }
}

GalagaAudio::GalagaAudio()
 : waveform_ready_(false), active_voice_mask_(0), sample_ring_(kMaxCapturedSamples),
   sample_ring_start_(0), sample_ring_count_(0), samples_cache_valid_(true) {
    waveform_signed_.fill(0);
    init54xxTables();
    reset();
}

void GalagaAudio::init54xxTables(){
    const double scaler=(static_cast<double>(GalagaTiming::MasterClockHz)/12.0)/
                        static_cast<double>(GalagaTiming::AudioSampleRateHz);
    n54_rng_f0_=static_cast<u32>((static_cast<double>(kPrecisionOne)/543.0)*scaler+0.5);
    n54_rng_f1_=static_cast<u32>((static_cast<double>(kPrecisionOne)/711.0)*scaler+0.5);
    n54_rng_delay_=static_cast<u32>((static_cast<double>(kPrecisionOne)/209.0)*scaler+0.5);
    n54_speeds_[0]=static_cast<u32>(static_cast<double>(kPrecisionOne)*scaler+0.5);
    for(int i=1;i<256;++i){
        int cycles=0; for(int b=0;b<8;++b) if(i&(1<<b)) cycles+=kCyclesPerBit[b];
        n54_speeds_[static_cast<std::size_t>(i)]=static_cast<u32>((static_cast<double>(kPrecisionOne)/cycles)*scaler+0.5);
    }
    n54_speeds_[256]=static_cast<u32>((static_cast<double>(kPrecisionOne)/1003.0)*scaler+0.5);
    const double g0=1.0/47000.0,g1=1.0/22000.0,g2=1.0/10000.0,g3=1.0/4700.0;
    const double gtotal=g0+g1+g2+g3;
    for(int value=0;value<16;++value){
        double on=0.0;
        if(value&1)on+=g0;
        if(value&2)on+=g1;
        if(value&4)on+=g2;
        if(value&8)on+=g3;
        n54_dac_voltage_[static_cast<std::size_t>(value)]=4.0*(on/gtotal)-2.0;
    }
    const double rdac=parallel4(47000.0,22000.0,10000.0,4700.0);
    setupBandpass(n54_filter_a_,rdac+150000.0,22000.0,470000.0,0.01e-6,0.01e-6,1.0);
    setupBandpass(n54_filter_b_,rdac+47000.0,10000.0,150000.0,0.01e-6,0.01e-6,10000.0/33000.0);
    setupBandpass(n54_filter_c_,rdac+100000.0,22000.0,220000.0,0.001e-6,0.001e-6,10000.0/33000.0);
}

void GalagaAudio::setupBandpass(Filter2& f,double r1,double r2,double r3,double c1,double c2,double relativeGain){
    double gain,rin;
    if(r2==0.0){gain=1.0;rin=r1;} else {gain=r2/(r1+r2);rin=1.0/(1.0/r1+1.0/r2);}
    const double fc=1.0/(2.0*kPi*std::sqrt(rin*r3*c1*c2));
    const double damp=(c1+c2)/std::sqrt((r3/rin)*c1*c2);
    gain*=-r3/rin*c2/(c1+c2);
    const double sr=static_cast<double>(GalagaTiming::AudioSampleRateHz);
    const double twoT=2.0*sr,twoTSq=twoT*twoT;
    const double w=sr*2.0*std::tan(kPi*fc/sr),wSq=w*w;
    const double den=twoTSq+damp*w*twoT+wSq;
    f.a1=2.0*(-twoTSq+wSq)/den;
    f.a2=(twoTSq-damp*w*twoT+wSq)/den;
    f.b0=damp*w*twoT/den*gain*relativeGain; f.b1=0.0; f.b2=-f.b0;
    f.x0=f.x1=f.x2=f.y0=f.y1=f.y2=0.0;
}

void GalagaAudio::reset54xx(){
    n54_fetch_=0;n54_fetch_mode_=0;n54_a_=Envelope54();n54_b_=Envelope54();
    n54_rng_pos_=0;n54_rng_=0x0fff;n54_noise_a_=static_cast<int>(n54_rng_&1u);n54_noise_b_=0;
    n54_b_will_change_=false;n54_b_delay_pos_=0;n54_out_prev_=0;
    n54_filter_a_.x0=n54_filter_a_.x1=n54_filter_a_.x2=n54_filter_a_.y0=n54_filter_a_.y1=n54_filter_a_.y2=0.0;
    n54_filter_b_.x0=n54_filter_b_.x1=n54_filter_b_.x2=n54_filter_b_.y0=n54_filter_b_.y1=n54_filter_b_.y2=0.0;
    n54_filter_c_.x0=n54_filter_c_.x1=n54_filter_c_.x2=n54_filter_c_.y0=n54_filter_c_.y1=n54_filter_c_.y2=0.0;
    exact54xx_outputs_.fill(0);
}

void GalagaAudio::set54xxExactOutputs(u8 out0,u8 out1,u8 out2){
    exact54xx_outputs_[0]=static_cast<u8>(out0&0x0f);
    exact54xx_outputs_[1]=static_cast<u8>(out1&0x0f);
    exact54xx_outputs_[2]=static_cast<u8>(out2&0x0f);
}

void GalagaAudio::reset(){
    enabled_=false; registers_.fill(0);
    for(auto& v:voices_){v.frequency=0;v.accumulator=0;v.waveform=0;v.volume=0;}
    sample_ring_start_=0;sample_ring_count_=0;samples_linear_cache_.clear();samples_cache_valid_=true;
    active_voice_mask_=0;cycle_remainder_=0;samples_generated_=0;captured_sample_base_index_=0;
    register_writes_=0;nonzero_register_writes_=0;reset54xx();
}

GalagaAudioStateSnapshot GalagaAudio::captureState() const{
    GalagaAudioStateSnapshot s; s.enabled=enabled_;s.registers=registers_;s.voices=voices_;copyCapturedSamples(s.samples);
    s.cycle_remainder=cycle_remainder_;s.samples_generated=samples_generated_;s.captured_sample_base_index=captured_sample_base_index_;
    s.register_writes=register_writes_;s.nonzero_register_writes=nonzero_register_writes_;
    s.exact54xx_mode=exact54xx_mode_;s.exact54xx_outputs=exact54xx_outputs_;return s;
}
void GalagaAudio::restoreState(const GalagaAudioStateSnapshot& s){
    enabled_=s.enabled;registers_=s.registers;voices_=s.voices;active_voice_mask_=0;
    for(std::size_t i=0;i<voices_.size();++i) if(voices_[i].volume) active_voice_mask_|=static_cast<u8>(1u<<i);
    sample_ring_start_=0;sample_ring_count_=std::min<std::size_t>(s.samples.size(),kMaxCapturedSamples);
    for(std::size_t i=0;i<sample_ring_count_;++i)sample_ring_[i]=s.samples[i];
    samples_linear_cache_.assign(s.samples.begin(),s.samples.begin()+static_cast<std::ptrdiff_t>(sample_ring_count_));samples_cache_valid_=true;
    cycle_remainder_=s.cycle_remainder;samples_generated_=s.samples_generated;captured_sample_base_index_=s.captured_sample_base_index;
    register_writes_=s.register_writes;nonzero_register_writes_=s.nonzero_register_writes;reset54xx();
    exact54xx_mode_=s.exact54xx_mode;exact54xx_outputs_=s.exact54xx_outputs;
}
void GalagaAudio::clearSamples(){sample_ring_start_=0;sample_ring_count_=0;samples_linear_cache_.clear();samples_cache_valid_=true;captured_sample_base_index_=samples_generated_;}
void GalagaAudio::copyCapturedSamples(std::vector<s16>& out) const{
    out.clear();out.reserve(sample_ring_count_);if(!sample_ring_count_)return;
    const std::size_t first=std::min(sample_ring_count_,kMaxCapturedSamples-sample_ring_start_);
    out.insert(out.end(),sample_ring_.begin()+static_cast<std::ptrdiff_t>(sample_ring_start_),sample_ring_.begin()+static_cast<std::ptrdiff_t>(sample_ring_start_+first));
    const std::size_t second=sample_ring_count_-first;if(second)out.insert(out.end(),sample_ring_.begin(),sample_ring_.begin()+static_cast<std::ptrdiff_t>(second));
}
const std::vector<s16>& GalagaAudio::pendingSamples() const{if(!samples_cache_valid_){copyCapturedSamples(samples_linear_cache_);samples_cache_valid_=true;}return samples_linear_cache_;}
void GalagaAudio::copySamplesSince(u64 absoluteIndex,std::vector<s16>& out,u64& nextIndex) const{
    out.clear();const u64 oldest=captured_sample_base_index_,newest=oldest+static_cast<u64>(sample_ring_count_);u64 start=absoluteIndex<oldest?oldest:absoluteIndex;if(start>newest)start=newest;
    const std::size_t offset=static_cast<std::size_t>(start-oldest),wanted=sample_ring_count_-offset;out.reserve(wanted);
    if(wanted){std::size_t pos=sample_ring_start_+offset;if(pos>=kMaxCapturedSamples)pos-=kMaxCapturedSamples;const std::size_t first=std::min(wanted,kMaxCapturedSamples-pos);
        out.insert(out.end(),sample_ring_.begin()+static_cast<std::ptrdiff_t>(pos),sample_ring_.begin()+static_cast<std::ptrdiff_t>(pos+first));const std::size_t second=wanted-first;if(second)out.insert(out.end(),sample_ring_.begin(),sample_ring_.begin()+static_cast<std::ptrdiff_t>(second));}
    nextIndex=newest;
}
void GalagaAudio::appendCapturedSample(s16 sample){
    if(sample_ring_count_>=kMaxCapturedSamples){const std::size_t drop=4096;sample_ring_start_+=drop;if(sample_ring_start_>=kMaxCapturedSamples)sample_ring_start_-=kMaxCapturedSamples;sample_ring_count_-=drop;captured_sample_base_index_+=drop;}
    std::size_t pos=sample_ring_start_+sample_ring_count_;if(pos>=kMaxCapturedSamples)pos-=kMaxCapturedSamples;sample_ring_[pos]=sample;++sample_ring_count_;samples_cache_valid_=false;
}
void GalagaAudio::setWaveformPROM(const std::vector<u8>& prom){waveform_prom_=prom;if(waveform_prom_.size()>0x100)waveform_prom_.resize(0x100);waveform_signed_.fill(0);waveform_ready_=waveform_prom_.size()>=0x100;for(std::size_t i=0;i<waveform_prom_.size();++i)waveform_signed_[i]=static_cast<s8>(static_cast<int>(waveform_prom_[i]&0x0f)-8);}
u8 GalagaAudio::registerValue(u8 index) const{return index<registers_.size()?registers_[index]:0xff;}
void GalagaAudio::writeRegister(u8 index,u8 value){if(index>=registers_.size())return;value&=0x0f;++register_writes_;if(value)++nonzero_register_writes_;if(registers_[index]==value)return;registers_[index]=value;rebuildVoiceForRegister(index);}
void GalagaAudio::rebuildVoiceForRegister(u8 index){
    int ch;if(index<0x10)ch=(static_cast<int>(index)-5)/5;else if(index==0x10)ch=0;else ch=(static_cast<int>(index)-0x11)/5;if(ch<0||ch>=3)return;
    const int rel=static_cast<int>(index)-ch*5;AudioVoiceState& voice=voices_[static_cast<std::size_t>(ch)];
    if(rel==0x05){voice.waveform=static_cast<u8>(registers_[index]&7);return;}
    if(rel>=0x10&&rel<=0x14){u32 f=(ch==0)?registers_[0x10]:0;f+=static_cast<u32>(registers_[ch*5+0x11])<<4;f+=static_cast<u32>(registers_[ch*5+0x12])<<8;f+=static_cast<u32>(registers_[ch*5+0x13])<<12;f+=static_cast<u32>(registers_[ch*5+0x14])<<16;voice.frequency=f;return;}
    if(rel==0x15){voice.volume=registers_[index];const u8 bit=static_cast<u8>(1u<<ch);if(voice.volume)active_voice_mask_|=bit;else active_voice_mask_&=static_cast<u8>(~bit);}
}

void GalagaAudio::start54A(){n54_a_.state=EnvSustain;n54_a_.pos=0;const int v=swappedNibbles(n54_a_.params[0]);n54_a_.add=n54_speeds_[static_cast<std::size_t>(v?v:256)];n54_a_.currentVolume=(n54_a_.params[3]>>4)&0x0f;n54_a_.releasePos=0;}
void GalagaAudio::start54B(){n54_b_.state=EnvSustain;n54_b_.pos=0;const int v=swappedNibbles(n54_b_.params[0]);n54_b_.add=n54_speeds_[static_cast<std::size_t>(v?v:256)];n54_b_.currentVolume=(n54_b_.params[3]>>4)&0x0f;n54_b_.releasePos=0;}
void GalagaAudio::write54xx(u8 value){
    if(n54_fetch_){const int total=4,index=total-n54_fetch_;if(n54_fetch_mode_==1&&index>=0&&index<4)n54_a_.params[static_cast<std::size_t>(index)]=value;else if(n54_fetch_mode_==2&&index>=0&&index<4)n54_b_.params[static_cast<std::size_t>(index)]=value;--n54_fetch_;if(!n54_fetch_)n54_fetch_mode_=0;return;}
    switch(value&0xf0){case 0x10:start54A();break;case 0x20:start54B();break;case 0x30:n54_fetch_=4;n54_fetch_mode_=1;break;case 0x40:n54_fetch_=4;n54_fetch_mode_=2;break;default:break;}
}
void GalagaAudio::triggerExplosion(){write54xx(0x40);write54xx(0x30);write54xx(0x30);write54xx(0x03);write54xx(0xdf);write54xx(0x20);}
int GalagaAudio::calc54(const Envelope54& env,bool typeB) const{const int noise=typeB?n54_noise_b_:n54_noise_a_;switch(env.state){case EnvSustain:return noise*env.currentVolume;case EnvPause:return 0;case EnvRelease:return noise*kReleaseTable[env.currentVolume&0x0f][env.releasePos&7];default:return 0;}}
void GalagaAudio::advance54Envelope(Envelope54& env){
    if(env.state==EnvOff||!env.add) return;
    env.pos+=env.add;
    const u64 events=env.pos>>26;
    env.pos&=kPrecisionMask;
    if(!events) return;
    int v;
    switch(env.state){case EnvSustain:env.state=EnvPause;env.currentVolume=0;v=swappedNibbles(env.params[1]);env.add=n54_speeds_[static_cast<std::size_t>(v)];break;
        case EnvPause:env.state=EnvRelease;env.currentVolume=env.params[3]&0x0f;env.releasePos=0;v=swappedNibbles(env.params[2]);env.add=n54_speeds_[static_cast<std::size_t>(v)];break;
        case EnvRelease:if(env.releasePos<7){++env.releasePos;v=swappedNibbles(env.params[2]);env.add=n54_speeds_[static_cast<std::size_t>(v)];}else{env.state=EnvOff;env.add=0;}break;default:break;}
}
void GalagaAudio::noise54Step(){
    n54_rng_pos_+=n54_noise_a_?n54_rng_f1_:n54_rng_f0_;u64 shifts=n54_rng_pos_>>26;n54_rng_pos_&=kPrecisionMask;if(!n54_b_will_change_)n54_b_delay_pos_=n54_rng_pos_;
    while(shifts--){const int b15=static_cast<int>((n54_rng_>>0)&1u),b04=static_cast<int>((n54_rng_>>11)&1u);n54_noise_a_=static_cast<int>(n54_rng_&1u);if(n54_out_prev_!=n54_noise_a_&&n54_noise_a_==0)n54_b_will_change_=!n54_b_will_change_;n54_out_prev_=n54_noise_a_;n54_rng_=(n54_rng_>>1)|(static_cast<u32>(b04^b15)<<14);}
    if(n54_b_will_change_){n54_b_delay_pos_+=n54_rng_delay_;if((n54_b_delay_pos_>>26)!=0){n54_noise_b_^=1;n54_b_will_change_=false;}}
}
void GalagaAudio::advance54xx(){if(n54_fetch_)return;advance54Envelope(n54_a_);advance54Envelope(n54_b_);noise54Step();}
double GalagaAudio::filter54Step(Filter2& f,double input){f.x0=input;f.y0=-f.a1*f.y1-f.a2*f.y2+f.b0*f.x0+f.b1*f.x1+f.b2*f.x2;f.x2=f.x1;f.x1=f.x0;f.y2=f.y1;f.y1=f.y0;if(f.y0>1.5)f.y0=1.5;if(f.y0<-2.0)f.y0=-2.0;return f.y0;}
double GalagaAudio::dac54CenteredVoltage(u8 value){
    value&=0x0f;
    const double g0=1.0/47000.0,g1=1.0/22000.0,g2=1.0/10000.0,g3=1.0/4700.0;
    const double total=g0+g1+g2+g3;
    double on=0.0;
    if(value&1)on+=g0;
    if(value&2)on+=g1;
    if(value&4)on+=g2;
    if(value&8)on+=g3;
    return 4.0*(on/total)-2.0; // 4 V DAC drive around the board's 2 V VREF
}

double GalagaAudio::generate54xxSample(){
    if(exact54xx_mode_){
        const double v0=filter54Step(n54_filter_a_,n54_dac_voltage_[exact54xx_outputs_[0]&0x0f]);
        const double v1=filter54Step(n54_filter_b_,n54_dac_voltage_[exact54xx_outputs_[1]&0x0f]);
        const double v2=filter54Step(n54_filter_c_,n54_dac_voltage_[exact54xx_outputs_[2]&0x0f]);
        return -(v0+v1+v2)*0.33*40800.0*0.90;
    }
    const int a=calc54(n54_a_,false),b=calc54(n54_b_,true);
    const double va=filter54Step(n54_filter_a_,4.0/15.0*a-2.0),vb=filter54Step(n54_filter_b_,4.0/15.0*b-2.0);
    advance54xx();
    return -(va+vb)*0.33*40800.0*0.90;
}

s16 GalagaAudio::generateSample(){
    if(!enabled_) return 0;
    double scaled=0.0;
    if(waveform_ready_&&active_voice_mask_){int mix=0;for(std::size_t i=0;i<voices_.size();++i)if(active_voice_mask_&static_cast<u8>(1u<<i)){AudioVoiceState& v=voices_[i];const u32 pos=(v.accumulator>>16)&0x1f,address=(static_cast<u32>(v.waveform&7)<<5)|pos;mix+=waveform_signed_[address]*static_cast<int>(v.volume);v.accumulator+=v.frequency;}scaled+=static_cast<double>((mix*32768)/(128*3))*(0.90*10.0/16.0);}
    scaled+=generate54xxSample();if(scaled>32767.0)scaled=32767.0;if(scaled<-32768.0)scaled=-32768.0;return static_cast<s16>(scaled);
}
void GalagaAudio::tick(int cpuCycles){if(cpuCycles<=0)return;const u32 divisor=static_cast<u32>(GalagaTiming::CpuCyclesPerAudioSample),total=cycle_remainder_+static_cast<u32>(cpuCycles);u32 count=total/divisor;cycle_remainder_=total%divisor;while(count--){appendCapturedSample(generateSample());++samples_generated_;}}

} // namespace board_galaga
