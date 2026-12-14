// Created by Jacob Hodgkins
// Pole Position audio implementation.  The WSG and engine paths follow the
// documented Namco register/data paths. The 52XX and 54XX consume the live
// DAC outputs of their exact embedded MB88xx programs; legacy HLE remains
// only as a fallback/debug path.
#include "PolePositionAudio.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace board_polepositionii {
namespace {
constexpr u32 CPU_HZ=3072000;
constexpr u32 SAMPLE_HZ=192000;
constexpr double PI=3.14159265358979323846;
constexpr int WSG_FRAC_BITS=17; // 48 kHz WSG clock doubled twice to 192 kHz
constexpr int PRECISION_SH=26;
constexpr u32 PRECISION_ONE=(1u<<PRECISION_SH);
constexpr u32 PRECISION_MASK=PRECISION_ONE-1;

inline s16 clamp16(int v){return static_cast<s16>(std::max(-32768,std::min(32767,v)));}
inline int swappedNibbles(u8 v){return ((v&0xf0)>>4)|((v&0x0f)<<4);}

const int cyclesPerBit54[8]={19936,29967,49444,89401,168395,327471,645454,1280209};
const u8 releaseTable54[16][8]={
 {0,0,0,0,0,0,0,0},{1,0,0,0,0,0,0,0},{2,1,0,0,0,0,0,0},{3,2,1,0,0,0,0,0},
 {4,3,2,1,0,0,0,0},{5,3,2,1,0,0,0,0},{6,4,3,2,1,0,0,0},{7,5,3,2,1,0,0,0},
 {8,6,4,3,2,1,0,0},{9,6,4,3,2,1,0,0},{10,7,5,3,2,1,0,0},{11,7,6,4,3,2,1,0},
 {12,9,6,4,3,2,1,0},{13,9,6,4,3,2,1,0},{14,10,7,5,3,2,1,0},{15,11,8,6,4,3,2,1}
};

inline double parallel4(double a,double b,double c,double d){return 1.0/(1.0/a+1.0/b+1.0/c+1.0/d);}
inline double resistorDac4(unsigned code,double r0,double r1,double r2,double r3){
    const double r[4]={r0,r1,r2,r3};
    double gTotal=0.0,gHigh=0.0;
    for(unsigned b=0;b<4;++b){const double g=1.0/r[b];gTotal+=g;if(code&(1u<<b))gHigh+=g;}
    return gTotal?4.0*gHigh/gTotal:0.0;
}
}

PolePositionAudio::Filter2::Filter2(){reset();a1=a2=b0=b1=b2=0.0;}
void PolePositionAudio::Filter2::reset(){x0=x1=x2=y0=y1=y2=0.0;}
void PolePositionAudio::Filter2::setup(FilterType type,double fc,double damp,double gain,double sampleRate){
    const double twoOverT=2.0*sampleRate;
    const double twoOverTSq=twoOverT*twoOverT;
    const double w=sampleRate*2.0*std::tan(PI*fc/sampleRate);
    const double wSq=w*w;
    const double den=twoOverTSq+damp*w*twoOverT+wSq;
    a1=2.0*(-twoOverTSq+wSq)/den;
    a2=(twoOverTSq-damp*w*twoOverT+wSq)/den;
    if(type==LowPass){b0=b2=wSq/den;b1=2.0*b0;}
    else if(type==HighPass){b0=b2=twoOverTSq/den;b1=-2.0*b0;}
    else {b0=damp*w*twoOverT/den;b1=0.0;b2=-b0;}
    b0*=gain;b1*=gain;b2*=gain;reset();
}
void PolePositionAudio::Filter2::setupOpAmpBandPass(double r1,double r2,double r3,double c1,double c2,double sampleRate){
    double gain=1.0,rIn=r1;
    if(r2!=0.0){gain=r2/(r1+r2);rIn=1.0/(1.0/r1+1.0/r2);}
    const double fc=1.0/(2.0*PI*std::sqrt(rIn*r3*c1*c2));
    const double damp=(c1+c2)/std::sqrt((r3/rIn)*c1*c2);
    gain*=-r3/rIn*c2/(c1+c2);
    setup(BandPass,fc,damp,gain,sampleRate);
}
double PolePositionAudio::Filter2::step(double input){
    x0=input;
    y0=-a1*y1-a2*y2+b0*x0+b1*x1+b2*x2;
    x2=x1;x1=x0;y2=y1;y1=y0;
    return y0;
}

PolePositionAudio::PolePositionAudio():rom_(0){ring_.resize(RingCapacity);reset();}

void PolePositionAudio::setROM(const PolePositionROM* rom){
    rom_=rom;
    if(!rom_)return;
    for(int w=0;w<8;++w)for(int p=0;p<32;++p)waveTable_[w][p]=static_cast<s8>((rom_->namco[w*32+p]&0x0f)-8);
}

void PolePositionAudio::reset(){
    enabled_=true;engineOn_=false;engineLsb_=engineMsb_=0;
    soundRegs_.fill(0);wsgCounter_.fill(0);for(auto& w:waveTable_)w.fill(0);
    samplesGenerated_=ringBase_=0;commands52_=0;commands54ByClass_.fill(0);sampleFrac_=enginePhase_=0;ringHead_=ringCount_=0;

    // Engine filters from the original Pole Position analog chain.
    engineFilter_[0].setupOpAmpBandPass(220000.0,33000.0,390000.0,0.01e-6,0.01e-6,SAMPLE_HZ);
    engineFilter_[1].setupOpAmpBandPass(150000.0,22000.0,330000.0,0.0047e-6,0.0047e-6,SAMPLE_HZ);
    engineFilter_[2].setup(HighPass,950.0,1.0/0.707,1.0,SAMPLE_HZ);

    for(unsigned i=0;i<16;++i){
        n52DacTable_[i]=resistorDac4(i,100000.0,47000.0,22000.0,10000.0);
        n54DacTable_[i]=resistorDac4(i,47000.0,22000.0,10000.0,4700.0);
    }
    n52ExactMode_=false;n52ExactOutput_=0;n52Active_=false;n52Start_=n52End_=n52Pos_=0;n52Phase_=0.0;
    n52HighPass_.setup(HighPass,100.0,1.0/0.3,1.0,SAMPLE_HZ);
    n52LowPass_.setup(LowPass,1200.0,1.0/0.8,0.5,SAMPLE_HZ);

    n54ExactMode_=false;n54ExactOutputs_.fill(0);n54Fetch_=n54FetchMode_=0;n54ParA_.fill(0);n54ParB_.fill(0);n54ParC_.fill(0);n54A_=Env54();n54B_=Env54();
    n54Rng_=0x0fff;n54RngPhase_=n54RngDelayPhase_=0;n54NoiseA_=true;n54NoiseB_=false;n54NoisePrev_=false;n54NoiseBPending_=false;
    n54ScreechVolume_=0;n54ScreechPhase_=0;n54ScreechStep_=0;n54ScreechRng_=0x1ace1u;
    init54Tables();

    const double rinParallel=parallel4(4700.0,10000.0,22000.0,47000.0);
    const double r1[3]={22000.0,15000.0,22000.0};
    const double r2[3]={12000.0,15000.0,22000.0};
    const double r3[3]={120000.0,120000.0,180000.0};
    const double r4[3]={470.0,470.0,470.0};
    const double c[3]={0.0022e-6,0.022e-6,0.047e-6};
    const double rmin=470.0;
    for(int i=0;i<3;++i){
        n54Filter_[i].setupOpAmpBandPass(r1[i]+rinParallel,r2[i],r3[i],c[i],c[i],SAMPLE_HZ);
        const double scale=rmin/r4[i];n54Filter_[i].b0*=scale;n54Filter_[i].b1*=scale;n54Filter_[i].b2*=scale;
    }
    // Type-C tire screech HLE: wide, bright band passed noise. The command's
    // low nibble controls level/pitch as on the legacy Pole Position model.
    n54ScreechFilter_.setup(BandPass,6500.0,1.25,0.75,SAMPLE_HZ);

    if(rom_)setROM(rom_);
}

void PolePositionAudio::setEnabled(bool e){
    enabled_=e;
    if(!e){engineLsb_=engineMsb_=0;engineOn_=false;}
}

void PolePositionAudio::set54ExactOutputs(u8 out0,u8 out1,u8 out2){
    n54ExactOutputs_[0]=static_cast<u8>(out0&0x0f);
    n54ExactOutputs_[1]=static_cast<u8>(out1&0x0f);
    n54ExactOutputs_[2]=static_cast<u8>(out2&0x0f);
}

void PolePositionAudio::resetCustomIO(){
    // LS259 Q1 resets the 52XX/54XX custom MCUs on the real board.  Keep the
    // independent WSG/engine state intact; those are controlled by CLSON/Q2.
    n52ExactOutput_=0;n52Active_=false;n52Start_=n52End_=n52Pos_=0;n52Phase_=0.0;
    n52HighPass_.reset();n52LowPass_.reset();

    n54ExactOutputs_.fill(0);
    n54Fetch_=n54FetchMode_=0;
    n54ParA_.fill(0);n54ParB_.fill(0);n54ParC_.fill(0);
    n54A_=Env54();n54B_=Env54();
    n54Rng_=0x0fff;n54RngPhase_=n54RngDelayPhase_=0;
    n54NoiseA_=true;n54NoiseB_=false;n54NoisePrev_=false;n54NoiseBPending_=false;
    n54ScreechVolume_=0;n54ScreechPhase_=0;n54ScreechStep_=0;n54ScreechRng_=0x1ace1u;
    for(std::size_t i=0;i<n54Filter_.size();++i)n54Filter_[i].reset();
    n54ScreechFilter_.reset();
}

void PolePositionAudio::appendStereo(s16 left,s16 right){
    const s16 pair[2]={left,right};
    for(int n=0;n<2;++n){
        const s16 sample=pair[n];
        if(ringCount_<RingCapacity){
            ring_[(ringHead_+ringCount_)%RingCapacity]=sample;++ringCount_;
        }else{
            ring_[ringHead_]=sample;ringHead_=(ringHead_+1)%RingCapacity;++ringBase_;
        }
        ++samplesGenerated_;
    }
}

void PolePositionAudio::renderWsgSample(int& left,int& right){
    left=right=0;
    for(int ch=0;ch<8;++ch){
        const unsigned b=static_cast<unsigned>(ch)*4;
        const u32 freq=u32(soundRegs_[b])|(u32(soundRegs_[b+1])<<8);
        const u8 ctl=soundRegs_[b+0x23];
        const int fl=(soundRegs_[b+3]>>4)&15,fr=soundRegs_[b+3]&15;
        const int rl=(ctl>>4)&15,rr=(soundRegs_[b+2]>>4)&15;
        if(!(ctl&8) && (fl|fr|rl|rr)){
            const unsigned wave=ctl&7,pos=(wsgCounter_[ch]>>WSG_FRAC_BITS)&0x1f;
            const int sample=int(waveTable_[wave][pos])*26;
            // Upright cabinets combine front/rear speakers on each side.
            left += sample*(fl+rl);
            right += sample*(fr+rr);
        }
        wsgCounter_[ch]+=freq;
    }
}

int PolePositionAudio::renderEngineSample(){
    if(!rom_||!engineOn_)return 0;
    const u32 clock=(CPU_HZ/16u)*(((u32(engineMsb_)+1u)*64u+u32(engineLsb_)+1u))/(64u*64u);
    enginePhase_+=(clock<<12)/SAMPLE_HZ;
    const unsigned slot=(engineMsb_>>3)&7;
    const u8 raw=rom_->engine[slot*0x800+((enginePhase_>>12)&0x7ff)];
    // MAME's resistor model has each closed 4066 path at 200 ohms.
    static const double volumeTable[8]={0.28,0.36,0.48,0.56,0.73,0.81,0.93,1.01};
    const double input=(3.4/255.0*double(raw)-2.0)*volumeTable[slot];
    double current=0.0;
    static const double rout[3]={4700.0,7500.0,10000.0};
    const double rtotal=1.0/(1.0/4700.0+1.0/7500.0+1.0/10000.0);
    for(int i=0;i<3;++i){
        double y=engineFilter_[i].step(input);y=std::max(-2.0,std::min(1.5,y));current+=y/rout[i];
    }
    const double volts=current*rtotal/2.0;
    return static_cast<int>(volts*9000.0);
}

void PolePositionAudio::write52(u8 value){
    if(!rom_)return;
    value&=0x0f;
    if(!value)return;
    ++commands52_; // count real sample-play commands, not command 0/NOP
    if(n52ExactMode_)return; // firmware owns the address/DAC playback path
    const u32 start=u32(rom_->voice52[value-1])|(u32(rom_->voice52[value-1+0x10])<<8);
    const u32 end=u32(rom_->voice52[value])|(u32(rom_->voice52[value+0x10])<<8);
    n52Start_=std::min<u32>(start,rom_->voice52.size());
    n52End_=std::min<u32>(end,rom_->voice52.size());
    n52Pos_=0;n52Phase_=0.0;n52Active_=n52Start_<n52End_;
    n52HighPass_.reset();n52LowPass_.reset();
}

int PolePositionAudio::render52Sample(){
    if(n52ExactMode_){
        const double hp=n52HighPass_.step(n52DacTable_[n52ExactOutput_]-2.0);
        const double lp=n52LowPass_.step(hp);
        return static_cast<int>(lp*14000.0);
    }
    if(!rom_||!n52Active_)return 0;
    // Internal 52XX playback clock: 1.536 MHz / 384 = 4 kHz nibble rate.
    n52Phase_+=4000.0/double(SAMPLE_HZ);
    while(n52Phase_>=1.0){n52Phase_-=1.0;++n52Pos_;}
    const u32 length=(n52End_-n52Start_)*2u;
    if(n52Pos_>=length){n52Active_=false;return 0;}
    const u8 packed=rom_->voice52[n52Start_+(n52Pos_>>1)];
    const int nibble=((n52Pos_&1)?(packed>>4):packed)&0x0f;
    // The board uses a 100k/47k/22k/10k 4-bit resistor DAC feeding a
    // 2 V reference, followed by the 100 Hz HP / 1.2 kHz LP chain.
    const double hp=n52HighPass_.step(n52DacTable_[nibble]-2.0);
    const double lp=n52LowPass_.step(hp);
    return static_cast<int>(lp*14000.0);
}

void PolePositionAudio::init54Tables(){
    const double scaler=1536000.0/double(SAMPLE_HZ);
    n54RngF0_=static_cast<u32>((double(PRECISION_ONE)/543.0)*scaler);
    n54RngF1_=static_cast<u32>((double(PRECISION_ONE)/711.0)*scaler);
    n54RngDelay_=static_cast<u32>((double(PRECISION_ONE)/209.0)*scaler);
    n54Speeds_[0]=static_cast<u32>(double(PRECISION_ONE)*scaler);
    for(int i=1;i<256;++i){
        long long cycles=0;for(int b=0;b<8;++b)if(i&(1<<b))cycles+=cyclesPerBit54[b];
        n54Speeds_[i]=static_cast<u32>((double(PRECISION_ONE)/double(cycles))*scaler);
    }
    n54Speeds_[256]=static_cast<u32>((double(PRECISION_ONE)/1003.0)*scaler);
}

void PolePositionAudio::start54A(){
    n54A_.state=EnvSustain;n54A_.pos=0;
    const int v=swappedNibbles(n54ParA_[0]);n54A_.add=n54Speeds_[v?v:256];n54A_.currentVolume=(n54ParA_[3]>>4)&15;
}
void PolePositionAudio::start54B(){
    n54B_.state=EnvSustain;n54B_.pos=0;
    const int v=swappedNibbles(n54ParB_[0]);n54B_.add=n54Speeds_[v?v:256];n54B_.currentVolume=(n54ParB_[3]>>4)&15;
}

void PolePositionAudio::advance54Envelope(Env54& e,const std::array<u8,4>& par){
    if(e.state==EnvOff)return;
    e.pos+=e.add;
    if((e.pos>>PRECISION_SH)==0)return;
    e.pos&=PRECISION_MASK;
    switch(e.state){
        case EnvSustain:{
            e.state=EnvPause;e.currentVolume=0;
            const int v=swappedNibbles(par[1]);e.add=n54Speeds_[v];
            break;
        }
        case EnvPause:{
            e.state=EnvRelease;e.currentVolume=par[3]&15;e.releasePos=0;
            const int v=swappedNibbles(par[2]);e.add=n54Speeds_[v];
            break;
        }
        case EnvRelease:{
            if(e.releasePos<7){
                const int v=swappedNibbles(par[2]);e.add=n54Speeds_[v];++e.releasePos;
            }else e.state=EnvOff;
            break;
        }
        default:break;
    }
}

void PolePositionAudio::step54Noise(){
    n54RngPhase_+=n54NoiseA_?n54RngF1_:n54RngF0_;
    unsigned shifts=n54RngPhase_>>PRECISION_SH;n54RngPhase_&=PRECISION_MASK;
    if(!n54NoiseBPending_)n54RngDelayPhase_=n54RngPhase_;
    while(shifts--){
        const bool b15=(n54Rng_&1)!=0,b04=((n54Rng_>>11)&1)!=0;
        n54NoiseA_=(n54Rng_&1)!=0;
        if(n54NoisePrev_!=n54NoiseA_ && !n54NoiseA_)n54NoiseBPending_=!n54NoiseBPending_;
        n54NoisePrev_=n54NoiseA_;n54Rng_=(n54Rng_>>1)|(u32(b04^b15)<<14);
    }
    if(n54NoiseBPending_){
        n54RngDelayPhase_+=n54RngDelay_;
        if(n54RngDelayPhase_>>PRECISION_SH){n54NoiseB_=!n54NoiseB_;n54NoiseBPending_=false;}
    }
}

int PolePositionAudio::calc54Envelope(const Env54& e,bool noiseBit) const{
    if(e.state==EnvOff||e.state==EnvPause)return 0;
    if(e.state==EnvSustain)return noiseBit?e.currentVolume:0;
    return noiseBit?releaseTable54[std::max(0,std::min(15,e.currentVolume))][std::max(0,std::min(7,e.releasePos))]:0;
}

void PolePositionAudio::write54(u8 data){
    ++commands54ByClass_[(data>>4)&15];
    if(n54Fetch_){
        if(n54FetchMode_==1)n54ParA_[4-n54Fetch_]=data;
        else if(n54FetchMode_==2)n54ParB_[4-n54Fetch_]=data;
        else if(n54FetchMode_==3)n54ParC_[5-n54Fetch_]=data;
        --n54Fetch_;return;
    }
    switch(data&0xf0){
        case 0x10:start54A();break;
        case 0x20:start54B();break;
        case 0x30:n54Fetch_=4;n54FetchMode_=1;break;
        case 0x40:n54Fetch_=4;n54FetchMode_=2;break;
        case 0x60:n54Fetch_=5;n54FetchMode_=3;break;
        case 0x70:{
            const int level=data&0x0f;n54ScreechVolume_=static_cast<u8>(level);
            if(level==0){n54ScreechStep_=0;break;}
            const int adjusted=(data==0x78)?0x7e:data;
            const int playback=22050+(adjusted-0x70)*750;
            n54ScreechStep_=static_cast<u32>((u64(playback)<<24)/SAMPLE_HZ);
            break;
        }
        default:break;
    }
}

int PolePositionAudio::render54Sample(){
    double mix=0.0;
    if(n54ExactMode_){
        // Pole Position analog board wiring is not OUT0/1/2 in filter order:
        // CHANL1/filter 0 <- 54XX OUT2 (R1), CHANL2/filter 1 <- OUT1
        // (upper O nibble), CHANL3/filter 2 <- OUT0 (lower O nibble).
        const u8 dac[3]={n54ExactOutputs_[2],n54ExactOutputs_[1],n54ExactOutputs_[0]};
        for(int i=0;i<3;++i){
            double y=n54Filter_[i].step(n54DacTable_[dac[i]&0x0f]-2.0);
            y=std::max(-2.0,std::min(1.5,y));
            mix+=y*3000.0;
        }
        return static_cast<int>(mix);
    }

    if(n54Fetch_)return 0; // HLE fallback waits while parameter bytes arrive
    const int a=calc54Envelope(n54A_,n54NoiseA_); // OUT0 -> CHANL3/filter 2
    const int b=calc54Envelope(n54B_,n54NoiseB_); // OUT1 -> CHANL2/filter 1
    const int vals[3]={0,b,a};
    for(int i=0;i<3;++i){double y=n54Filter_[i].step(n54DacTable_[vals[i]&0x0f]-2.0);y=std::max(-2.0,std::min(1.5,y));mix+=y*3000.0;}
    advance54Envelope(n54A_,n54ParA_);advance54Envelope(n54B_,n54ParB_);step54Noise();

    if(n54ScreechVolume_&&n54ScreechStep_){
        n54ScreechPhase_+=n54ScreechStep_;
        while(n54ScreechPhase_>=(1u<<24)){
            n54ScreechPhase_-=(1u<<24);
            const u32 bit=((n54ScreechRng_>>0)^(n54ScreechRng_>>3))&1u;
            n54ScreechRng_=(n54ScreechRng_>>1)|(bit<<16);
        }
        const double noise=(n54ScreechRng_&1u)?1.0:-1.0;
        mix+=n54ScreechFilter_.step(noise)*(double(n54ScreechVolume_)/15.0)*7000.0;
    }
    return static_cast<int>(mix);
}

void PolePositionAudio::tick(int cycles){
    sampleFrac_+=static_cast<u32>(cycles)*SAMPLE_HZ;
    while(sampleFrac_>=CPU_HZ){
        sampleFrac_-=CPU_HZ;
        int left=0,right=0;
        if(enabled_){
            renderWsgSample(left,right);
            const int engine=renderEngineSample();
            left+=engine;right+=engine;
        }
        // 52XX/54XX are not gated by CLSON on the original board and feed
        // both sides after the stand-up cabinet's front/rear combination.
        const int custom=render52Sample()+render54Sample();
        left+=custom;right+=custom;
        appendStereo(clamp16(left),clamp16(right));
    }
}

void PolePositionAudio::copySamplesSince(u64 cursor,std::vector<s16>& out,u64& next) const{
    const u64 end=ringBase_+ringCount_;
    // samplesGenerated_/ringBase_ restart from zero on a machine reset. If a
    // host consumer still holds a cursor from before that reset, recover at
    // the oldest sample in the new generation instead of remaining silent
    // until the new counter eventually catches the stale cursor.
    const u64 begin=(cursor>end)?ringBase_:std::max(cursor,ringBase_);
    next=end;out.clear();
    if(begin>=end)return;
    const std::size_t count=static_cast<std::size_t>(end-begin);
    out.reserve(count);
    std::size_t idx=(ringHead_+static_cast<std::size_t>(begin-ringBase_))%RingCapacity;
    const std::size_t first=std::min(count,RingCapacity-idx);
    out.insert(out.end(),ring_.begin()+idx,ring_.begin()+idx+first);
    if(first<count)out.insert(out.end(),ring_.begin(),ring_.begin()+(count-first));
}

} // namespace board_polepositionii
