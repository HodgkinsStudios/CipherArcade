#include "BerzerkAudio.h"
#include "../core/Timing.h"
#include <algorithm>
#include <cmath>

namespace board_berzerk {

// Compact S14001A implementation based on the documented silicon state machine.
S14001Speech::S14001Speech() : rom_(0x1000, 0xff) { reset(); }
void S14001Speech::reset() {
    if (rom_.size() != 0x1000) rom_.assign(0x1000, 0xff);
    s1_=s2_=Idle; phase1_=false; busy_=start_=false; word_=0;
    out1_=out2_=7; old1_=old2_=0; len1_=len2_=rep1_=rep2_=0;
    stop1_=stop2_=voiced1_=voiced2_=silence1_=silence2_=false;
    darHi1_=darHi2_=darLo1_=darLo2_=cwar1_=cwar2_=addr1_=addr2_=0;
    darCarry_=quarterCarry_=repeatCarry_=lengthCarry_=false;
    clock_hz_=19531.25; gain_=0.0;
}
void S14001Speech::setROM(const std::vector<u8>& d) { rom_.assign(0x1000,0xff); for(size_t i=0;i<d.size()&&i<rom_.size();++i)rom_[i]=d[i]; }
u8 S14001Speech::read(u16 a) const { return rom_[a & 0x0fff]; }
void S14001Speech::pulseStart() {
    // Hardware/software performs START high then low. The edge selects
    // WORDWAIT, but it does not itself advance the S14001A clock.
    if (!start_) s1_ = WordWait;
    start_ = true;
    start_ = false;
}
u8 S14001Speech::delta2(bool voiced,u8 q,u8 a,u8 d){ if(voiced&&(q&1)) a^=3; const unsigned shift=(~static_cast<unsigned>(a)<<1)&6u; return static_cast<u8>((d >> shift) & 3u); }
void S14001Speech::increment(bool voiced,u8 q,bool qs,u8 d,u8 old,u8& no,u8& amt,bool& add){
    if(q==0&&qs) old=2;
    static const u8 inc[4][4]={{3,3,1,1},{1,1,0,0},{0,0,1,1},{1,1,3,3}};
    const bool mir=(q&1)!=0; if(!voiced||!mir){amt=inc[d][old];add=d>=2;}else{amt=inc[old][d];add=old<2;} no=d; if(voiced&&qs&&mir)amt=0;
}
u8 S14001Speech::output(bool voiced,bool sil,u8 q,bool qs,u8 old,u8 amt,bool add){ if(sil||(voiced&&(q&2)))return 7; if(q==0&&qs)old=7; u8 t=old; if(!add)t^=15; int v=t+amt; if(v>15)v=15; t=static_cast<u8>(v); if(!add)t^=15; return t; }
void S14001Speech::halfClock(){
    if(phase1_){ phase1_=false; s2_=s1_;darHi2_=darHi1_;darLo2_=darLo1_;cwar2_=cwar1_;stop2_=stop1_;voiced2_=voiced1_;silence2_=silence1_;len2_=len1_;rep2_=rep1_;old2_=old1_;out2_=out1_;addr2_=addr1_;darCarry_=darLo2_==0x1f;quarterCarry_=darCarry_&&((len2_&3)==3);repeatCarry_=quarterCarry_&&((len2_&0x0c)==0x0c);lengthCarry_=repeatCarry_&&(len2_==0x7f);return; }
    phase1_=true;
    switch(s1_){
    case Idle: out1_=7; if(start_)s1_=WordWait; busy_=false; break;
    case WordWait: darHi1_=(word_&0x3c)>>2;darLo1_=(word_&3)<<3;addr1_=(darHi1_<<3)|(darLo1_>>2);out1_=7;s1_=start_?WordWait:CwarMsb;busy_=true;break;
    case CwarMsb: cwar1_=static_cast<u16>(read(addr2_)<<4);darLo1_=static_cast<u16>((darLo1_+4)&0x1f);addr1_=(darHi1_<<3)|(darLo1_>>2);out1_=7;s1_=start_?WordWait:CwarLsb;break;
    case CwarLsb: cwar1_=static_cast<u16>(cwar2_|(read(addr2_)>>4));addr1_=cwar1_;out1_=7;s1_=start_?WordWait:DarMsb;break;
    case DarMsb: darHi1_=static_cast<u16>(read(addr2_)<<1);darLo1_=0;cwar1_++;addr1_=cwar1_;out1_=7;s1_=start_?WordWait:CtrlBits;break;
    case CtrlBits:{u8 d=read(addr2_);stop1_=(d&0x80)!=0;voiced1_=(d&0x40)!=0;silence1_=(d&0x20)!=0;rep1_=d&3;len1_=static_cast<u8>((d&0x1f)<<2);darLo1_=0;cwar1_++;addr1_=(darHi1_<<3)|(darLo1_>>2);out1_=7;s1_=start_?WordWait:Play;break;}
    case Play:{u8 amt;bool add;u8 d=delta2(voiced2_,len2_&3,darLo2_&3,read(addr2_));increment(voiced2_,len2_&3,darLo2_==0,d,old2_,old1_,amt,add);out1_=output(voiced2_,silence2_,len2_&3,darLo2_==0,out2_,amt,add);darLo1_++;
        if(darCarry_){darLo1_=0;len1_=static_cast<u8>((len1_+1)&0x7f);} if(voiced2_&&repeatCarry_){len1_&=0x70;len1_|=static_cast<u8>(rep1_<<2);darHi1_=static_cast<u16>((darHi1_+1)&0x1ff);} if(!voiced2_&&darCarry_)darHi1_=static_cast<u16>((darHi1_+1)&0x1ff);
        u16 lo=darLo1_; if(voiced2_&&(len1_&1))lo^=0x1f;addr1_=static_cast<u16>((darHi1_<<3)|(lo>>2)); if(start_)s1_=WordWait;else if(stop2_&&lengthCarry_)s1_=Delay;else if(lengthCarry_){s1_=DarMsb;addr1_=cwar1_;}else s1_=Play; break;}
    case Delay: out1_=7;s1_=start_?WordWait:Idle;break; }
}
double S14001Speech::step(){ halfClock(); halfClock(); return (static_cast<int>(out2_)-7)/8.0*gain_; }

BerzerkAudio::BerzerkAudio():ring_(192000,0),ring_start_(0),ring_count_(0),base_index_(0),samples_generated_(0){reset();}
void BerzerkAudio::reset(){for(auto&t:timers_){t.cr=0;t.timer=0;t.counter=0;t.state=false;t.leftovers=0;t.rises=0;}msb_latch_=lsb_latch_=sfxctrl_=0;volume_.fill(0);lfsr_[0]=lfsr_[1]=lfsr_[2]=lfsr_[3]=0xffffffffu;lfsr_oldxor_=0;clock_frac_=sample_frac_=cpu_sample_frac_=0;speech_hold_=0;speech_.reset();ring_start_=ring_count_=0;base_index_=samples_generated_=0;}
void BerzerkAudio::applyClock(Timer&t,int clocks){ if(clocks<=0)return; if(t.cr&4){while(clocks>int(t.counter&0xff)){clocks-=int(t.counter&0xff)+1;u8 hi=t.counter>>8;u8 lo=t.timer&0xff; if(hi==0){t.state=false;t.counter=t.timer;}else{--hi;t.counter=(u16(hi)<<8)|lo;if(hi==0){t.state=true;++t.rises;}}}t.counter=static_cast<u16>((t.counter&0xff00)|((t.counter-clocks)&0xff));}else{while(clocks>int(t.counter)){clocks-=int(t.counter)+1;t.state=!t.state;if(t.state)++t.rises;t.counter=t.timer;}t.counter=static_cast<u16>(t.counter-clocks);} }
int BerzerkAudio::updateNoise(int clocks){int n=0;for(int i=0;i<clocks;++i){u32 nx=(lfsr_[3]^lfsr_[2])>>31;lfsr_[3]=(lfsr_[3]<<1)|(lfsr_[2]>>31);lfsr_[2]=(lfsr_[2]<<1)|(lfsr_[1]>>31);lfsr_[1]=(lfsr_[1]<<1)|(lfsr_[0]>>31);lfsr_[0]=(lfsr_[0]<<1)|(nx^lfsr_oldxor_);lfsr_oldxor_=nx;if((lfsr_[2]&3)==1)++n;}return n;}
s16 BerzerkAudio::generateSample(){ const double shclock=3579545.0/4.0; clock_frac_+=shclock/double(SampleRate);int clocks=int(clock_frac_);clock_frac_-=clocks;bool noisy=((timers_[0].cr&timers_[1].cr&timers_[2].cr&2)==0);int noise=0;if((timers_[0].cr&1)==0){if(noisy&&!(sfxctrl_&1))noise=updateNoise(clocks);u64 before=timers_[0].rises;applyClock(timers_[0],(timers_[0].cr&2)?clocks:noise);if(noisy&&(sfxctrl_&1))noise=updateNoise(int(timers_[0].rises-before));applyClock(timers_[1],(timers_[1].cr&2)?clocks:noise);int c=(timers_[2].cr&2)?clocks:noise;if(timers_[2].cr&1){c+=timers_[2].leftovers;timers_[2].leftovers=c%8;c/=8;}applyClock(timers_[2],c);}int sfxMix=0;if(timers_[0].state&&!(sfxctrl_&2)&&(timers_[0].cr&0x80))sfxMix+=volume_[0];if(timers_[1].state&&(timers_[1].cr&0x80))sfxMix+=volume_[1];if(timers_[2].state&&(timers_[2].cr&0x80))sfxMix+=volume_[2];
    // Berzerk routes the Exidy SFX device to the mono speaker at gain 0.33.
    int mix = static_cast<int>(std::lround(static_cast<double>(sfxMix) * 0.33));
    // Speech chip has a software-selectable 19.5-34.7 kHz clock. Integrate it
    // into the 192 kHz host stream with nearest-neighbour hold, like a DAC.
    sample_frac_ += speech_.clockHz()/double(SampleRate); while(sample_frac_>=1.0){speech_hold_=speech_.step();sample_frac_-=1.0;} mix += int(speech_hold_*16384.0); if(mix>32767)mix=32767;if(mix<-32768)mix=-32768;return static_cast<s16>(mix);}
void BerzerkAudio::append(s16 s){if(ring_count_<ring_.size()){ring_[(ring_start_+ring_count_)%ring_.size()]=s;++ring_count_;}else{ring_[ring_start_]=s;ring_start_=(ring_start_+1)%ring_.size();++base_index_;}++samples_generated_;}
void BerzerkAudio::tick(int cpuCycles){if(cpuCycles<=0)return;cpu_sample_frac_+=double(cpuCycles)*double(SampleRate)/double(BerzerkTiming::CpuClockHz);int n=int(cpu_sample_frac_);cpu_sample_frac_-=n;for(int i=0;i<n;++i)append(generateSample());}
void BerzerkAudio::write6840(u8 o,u8 d){o&=7;if(o==0){if(timers_[1].cr&1)timers_[0].cr=d;else timers_[2].cr=d;}else if(o==1)timers_[1].cr=d;else if(o==2||o==4||o==6)msb_latch_=d;else{int ch=(o-3)/2;timers_[ch].timer=static_cast<u16>((u16(msb_latch_)<<8)|d);if(!(timers_[ch].cr&0x10))timers_[ch].counter=timers_[ch].timer;}}
u8 BerzerkAudio::read6840(u8 o){o&=7;if(o==0||o==1)return 0;if(o==2||o==4||o==6){int ch=(o>>1)-1;lsb_latch_=timers_[ch].counter&0xff;return timers_[ch].counter>>8;}return lsb_latch_;}
void BerzerkAudio::writeSfx(u8 bank,u8 d){if(bank==0)sfxctrl_=d;else if(bank<=3)volume_[bank-1]=((d&7)*(32767/6))/7;}
void BerzerkAudio::writeRegister(u8 o,u8 d){o&=7;if(o==4){switch(d>>6){case 0:speech_.setWord(d&0x3f);speech_.pulseStart();break;case 1:{speech_.setGain(((d>>3)&7)/7.0);int div=16-(d&7);speech_.setClock(2500000.0/div/8.0);break;}default:break;}}else if(o==6)writeSfx(d>>6,d);else write6840(o,d);}
u8 BerzerkAudio::readRegister(u8 o){o&=7;if(o==4)return speech_.busy()?0x00:0x40;if(o==6)return 0;return read6840(o);}
void BerzerkAudio::copySamplesSince(u64 idx,std::vector<s16>&out,u64&next)const{out.clear();u64 oldest=base_index_;u64 newest=base_index_+ring_count_;if(idx<oldest)idx=oldest;if(idx>newest)idx=newest;out.reserve(static_cast<size_t>(newest-idx));for(u64 i=idx;i<newest;++i){size_t pos=(ring_start_+static_cast<size_t>(i-oldest))%ring_.size();out.push_back(ring_[pos]);}next=newest;}

} // namespace board_berzerk
