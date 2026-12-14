#include "ScrambleAudio.h"
#include "../core/Timing.h"
#include <algorithm>

namespace board_scramble {

ScrambleAudio::Chip::Chip()
    : selected(0),active(false),noiseCount(0),noisePrescale(false),noiseLfsr(1),
      envCount(0),envStep(0),envAttack(0),envHold(false),envAlternate(false),
      envHolding(false),envVolume(0) {
    r.fill(0);
    for(int i=0;i<3;++i){toneCount[i]=0;toneOutput[i]=false;}
}

ScrambleAudio::ScrambleAudio()
    : enabled_(true),sampleCycleRemainder_(0),psgTickRemainder_(0),
      dcInputPrevious_(0.0),dcOutputPrevious_(0.0),generated_(0),
      ring_(ScrambleTiming::AudioSampleRate*2),ringStart_(0),ringCount_(0),baseIndex_(0) { reset(); }

void ScrambleAudio::reset(){
    chip_[0]=Chip(); chip_[1]=Chip();
    for(auto& bank:filter_)for(auto& f:bank)f=FilterChannel();
    enabled_=true;
    sampleCycleRemainder_=0; psgTickRemainder_=0;
    dcInputPrevious_=dcOutputPrevious_=0.0;
    generated_=0; ringStart_=ringCount_=0; baseIndex_=0;
}

void ScrambleAudio::selectRegister(int chip,u8 value){
    if(chip<0||chip>1) return;
    Chip& c=chip_[chip];
    c.active=(value>>4)==0;
    if(c.active) c.selected=value&0x0f;
}

void ScrambleAudio::writeRegister(Chip& c,u8 reg,u8 value){
    reg&=15; c.r[reg]=value;
    if(reg==13){
        const u8 shape=value&0x0f;
        c.envAttack=(shape&0x04)?0x0f:0x00;
        if((shape&0x08)==0){
            c.envHold=true;
            c.envAlternate=c.envAttack!=0;
        }else{
            c.envHold=(shape&0x01)!=0;
            c.envAlternate=(shape&0x02)!=0;
        }
        c.envStep=0x0f;
        c.envHolding=false;
        c.envCount=0;
        c.envVolume=static_cast<u8>(c.envStep^c.envAttack);
    }
}
void ScrambleAudio::writeData(int chip,u8 value){
    if(chip<0||chip>1) return;
    Chip& c=chip_[chip];
    if(c.active) writeRegister(c,c.selected,value);
}

u8 ScrambleAudio::timerValue(u64 cyc){
    // Schematic-derived Konami timer chain. Recover the 14.318181 MHz
    // counter index from audio-Z80 cycles (the Z80 is clocked at /8).
    u32 cycles=static_cast<u32>((cyc*8u)%40960u);
    u8 hibit=0;
    if(cycles>=20480u){hibit=1;cycles-=20480u;}
    return static_cast<u8>((hibit<<7)|(((cycles>>14)&1u)<<6)|(((cycles>>13)&1u)<<5)|
                           (((cycles>>11)&1u)<<4)|0x0e);
}


void ScrambleAudio::setFilterOffset(u16 offset){
    // Address lines AV0..AV11 directly operate two CD4066 switches per
    // channel. Local chip 0 is the AY selected by ports 0x10/0x20 (3C in
    // the modern schematic model); local chip 1 is ports 0x40/0x80 (3D).
    for(int ch=0;ch<3;++ch){
        filter_[0][ch].mode=static_cast<u8>((offset>>(ch*2))&3u);
        filter_[1][ch].mode=static_cast<u8>((offset>>(6+ch*2))&3u);
    }
}

u8 ScrambleAudio::maskedRegisterValue(const Chip& c,u8 reg){
    static const u8 mask[16]={0xff,0x0f,0xff,0x0f,0xff,0x0f,0x1f,0xff,0x1f,0x1f,0x1f,0xff,0xff,0x0f,0xff,0xff};
    reg&=15;
    return c.r[reg]&mask[reg];
}

u8 ScrambleAudio::readData(int chip,u8 latch,u64 cyc) const {
    if(chip<0||chip>1) return 0xff;
    const Chip& c=chip_[chip];
    if(!c.active) return 0xff;
    const u8 reg=c.selected&15;
    // On Scramble AY #2: port A reads the sound latch and port B reads the
    // LS90-based timer chain. AY #1 has no external port callbacks.
    if(chip==1 && reg==14) return latch;
    if(chip==1 && reg==15) return timerValue(cyc);
    return maskedRegisterValue(c,reg);
}

void ScrambleAudio::tickChip(Chip& c){
    // One AY stream tick = input clock / 8. This mirrors MAME's compatibility
    // mode counter progression; period 0 behaves like period 1 for tone/noise.
    for(int ch=0;ch<3;++ch){
        const u16 period=static_cast<u16>(std::max<int>(1,((c.r[ch*2+1]&0x0f)<<8)|c.r[ch*2]));
        ++c.toneCount[ch];
        if(c.toneCount[ch]>=period){
            c.toneCount[ch]=static_cast<u16>(c.toneCount[ch]-period);
            c.toneOutput[ch]=!c.toneOutput[ch];
        }
    }

    const u16 noisePeriod=static_cast<u16>(std::max<int>(1,c.r[6]&0x1f));
    ++c.noiseCount;
    if(c.noiseCount>=noisePeriod){
        c.noiseCount=0;
        c.noisePrescale=!c.noisePrescale;
        if(!c.noisePrescale){
            const u32 bit=((c.noiseLfsr>>0)^(c.noiseLfsr>>3))&1u;
            c.noiseLfsr=(c.noiseLfsr>>1)|(bit<<16);
        }
    }

    if(!c.envHolding){
        const u32 rawPeriod=(static_cast<u32>(c.r[12])<<8)|c.r[11];
        // AY-3-8910 uses m_step=2 in MAME. Envelope period zero therefore
        // advances every PSG tick, exactly half the period of value 1.
        const u32 envPeriod=rawPeriod?rawPeriod*2u:1u;
        ++c.envCount;
        if(c.envCount>=envPeriod){
            c.envCount=0;
            --c.envStep;
            if(c.envStep<0){
                if(c.envHold){
                    if(c.envAlternate) c.envAttack^=0x0f;
                    c.envHolding=true;
                    c.envStep=0;
                }else{
                    if(c.envAlternate && (c.envStep&0x10)) c.envAttack^=0x0f;
                    c.envStep&=0x0f;
                }
            }
            c.envVolume=static_cast<u8>((c.envStep^c.envAttack)&0x0f);
        }
    }
}

int ScrambleAudio::channelLevelIndex(const Chip& c,int ch) const {
    const u8 mixer=c.r[7];
    const bool tonePass=c.toneOutput[ch] || ((mixer&(1u<<ch))!=0);
    const bool noisePass=((c.noiseLfsr&1u)!=0) || ((mixer&(1u<<(ch+3)))!=0);
    if(!(tonePass&&noisePass))return 0;
    const u8 vr=c.r[8+ch];
    return (vr&0x10)?(c.envVolume&15):(vr&0x0f);
}

double ScrambleAudio::applyFilter(int chip,int ch,int level){
    FilterChannel& f=filter_[chip][ch];
    const int mode=f.mode&3;

    // Current MAME's AY8910_RESISTOR_OUTPUT path feeds an equivalent MOSFET
    // resistance into the Konami analog netlist. These five precomputed values
    // per volume level are mathematically equivalent to that source resistor
    // plus RI=1k/RO=5k and the selected 270-ohm CD4066 branches:
    //   source = 5V * Gsrc
    //   inv0   = 1/(Gsrc + 1/5k)
    //   inv1   = 1/(Gsrc + 1/5k + 1/270)
    //   inv2   = 1/(Gsrc + 1/5k + 2/270)
    // Precomputing removes all divides/sqrt calls from the 192 kHz hot path
    // without changing the circuit result.
    struct Net { double source,inv0,inv1,inv2; };
    static const Net net[16]={
        {8.9653767645359056e-09,4999.955173518063,256.16686525791943,131.45079667024362},
        {9.4482915632170257e-06,4953.2007154691128,256.04304066200285,131.41818375116523},
        {1.3239964197452989e-05,4934.6652093024186,255.99333538885381,131.40508805856476},
        {1.9356615587582833e-05,4905.0547409435057,255.91319248794861,131.38396784623251},
        {2.8112580412084749e-05,4863.2806321618164,255.79855550011121,131.35374614967998},
        {4.1509095196033739e-05,4800.7261991878195,255.62336100661946,131.30753423822438},
        {6.0881894702262658e-05,4713.0599786541306,255.37043497122636,131.2407643304241},
        {9.9744233287665836e-05,4546.5116784950887,254.86456488302804,131.10702669316876},
        {0.00012050892085333218,4462.2580926818609,254.59509211622768,131.03568047897693},
        {0.00020193661669372899,4159.9531377569083,253.54384397914589,130.75664753131201},
        {0.0002874299531225329,3883.7064400070844,252.4494096891749,130.46495861987671},
        {0.00036563403087823073,3661.303018924134,251.4565298963013,130.19927679398864},
        {0.00048342513824486109,3370.5779085797562,249.97570665135433,129.80114250052893},
        {0.00062099697945084136,3084.5214786852298,248.26813735931944,129.33922086848676},
        {0.00077468462124258286,2817.4019992910876,246.38791449356486,128.82706013463746},
        {0.00094944540207582114,2564.8320259063767,244.28419062089162,128.24958003863904}
    };
    const Net& n=net[level&15];
    static const double switchConductance=1.0/270.0;
    double numer=n.source;
    if(mode&1)numer+=f.cap022*switchConductance;
    if(mode&2)numer+=f.cap047*switchConductance;
    const double node=numer*((mode==0)?n.inv0:((mode==3)?n.inv2:n.inv1));

    // Exact RC branch step factors at the internal 192 kHz source rate.
    if(mode&1)f.cap022+=(node-f.cap022)*0.083948212513704;
    if(mode&2)f.cap047+=(node-f.cap047)*0.336633836640796;
    return node/5000.0;
}

s16 ScrambleAudio::generateSample(){
    // Both AYs share the same 1.78975 MHz input clock. Their internal stream
    // counters advance at clock/8 = crystal/64. Rational accumulation avoids
    // floating-point phase drift at the deterministic 192 kHz source rate.
    psgTickRemainder_+=ScrambleTiming::SoundCrystalHz;
    const u64 threshold=ScrambleTiming::AudioSampleRate*64u;
    while(psgTickRemainder_>=threshold){
        psgTickRemainder_-=threshold;
        tickChip(chip_[0]); tickChip(chip_[1]);
    }

    double sumCurrent=0.0;
    for(int ci=0;ci<2;++ci)for(int ch=0;ch<3;++ch)
        sumCurrent+=applyFilter(ci,ch,channelLevelIndex(chip_[ci],ch));

    // UA741 inverting stage: Rf=2.2 kohm. The following 4.7 kohm / 200 ohm
    // output network attenuates the op-amp signal before the 0.15 uF coupling
    // capacitor. These are the component values in MAME's Konami netlist.
    const double opampVolts=-2200.0*sumCurrent;
    const double potVolts=opampVolts*(200.0/(4700.0+200.0));

    // AC coupling into approximately 100 kohm: RC=15 ms, fc~=10.61 Hz.
    const double hp=potVolts-dcInputPrevious_+0.999652838052437*dcOutputPrevious_;
    dcInputPrevious_=potVolts; dcOutputPrevious_=hp;
    if(!enabled_) return 0; // clocks/filters continue while board mute is active

    // MAME's netlist stream maps 0.05 V to unity output. Do the same before
    // converting to signed 16-bit PCM; natural clipping is therefore aligned
    // with the reference path instead of using an arbitrary gain constant.
    int v=static_cast<int>((hp/0.05)*32767.0);
    v=std::max(-32768,std::min(32767,v));
    return static_cast<s16>(v);
}

void ScrambleAudio::append(s16 s){
    if(ring_.empty()) return;
    if(ringCount_<ring_.size()){ ring_[(ringStart_+ringCount_)%ring_.size()]=s; ++ringCount_; }
    else { ring_[ringStart_]=s; ringStart_=(ringStart_+1)%ring_.size(); ++baseIndex_; }
}

void ScrambleAudio::tickMainCycles(int cycles){
    if(cycles<=0) return;
    sampleCycleRemainder_+=static_cast<u32>(cycles);
    // 3.072 MHz / 192 kHz = exactly 16 main CPU cycles per source sample.
    while(sampleCycleRemainder_>=16){sampleCycleRemainder_-=16;append(generateSample());++generated_;}
}

void ScrambleAudio::copySamplesSince(u64 absoluteIndex,std::vector<s16>& out,u64& nextIndex) const {
    out.clear(); u64 start=absoluteIndex; if(start<baseIndex_)start=baseIndex_; const u64 end=baseIndex_+ringCount_;
    if(start>end) start=end;
    out.reserve(static_cast<std::size_t>(end-start));
    for(u64 i=start;i<end;++i){std::size_t off=static_cast<std::size_t>(i-baseIndex_);out.push_back(ring_[(ringStart_+off)%ring_.size()]);}
    nextIndex=end;
}

} // namespace board_scramble
