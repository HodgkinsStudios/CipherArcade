// Created by Jacob Hodgkins
#include "TaitoSJAudio.h"
#include <algorithm>
#include <cmath>
#include <limits>
namespace board_elevatoraction {
TaitoSJAudio::TaitoSJAudio(){reset();}

void TaitoSJAudio::resetAyDevices(bool cold){
    for(auto& a:ay_){
        // AY device reset clears registers 0..13 but intentionally leaves the
        // two I/O data latches (14/15) untouched after initial construction.
        // This is observable if software re-enables an output port later.
        if(cold)a.r.fill(0);
        else for(int r=0;r<14;++r)a.r[r]=0;
        a.addr=0; a.active=false;
        for(int ch=0;ch<3;++ch){a.toneCount[ch]=0;a.toneDuty[ch]=0;a.toneOutput[ch]=0;}
        a.noise=1; a.noiseCount=0; a.noisePrescale=false;
        a.envCount=0; a.envLevel=0; a.envStep=0; a.envAttack=0;
        a.envHold=false; a.envAlternate=false; a.envHolding=false;
        // ay8910_reset_ym() writes shape register 13 with zero after resetting
        // the envelope object.  Reproduce that resulting state exactly.
        restartEnvelope(a);
    }

    // Register 7 reset takes all I/O ports high-impedance.  On the SJ board
    // those released pins are observed as FF by the DAC/status/NMI wiring.
    input_status_=0x0f;
    dac_=0xff;
    dac_vol_=0xff;
    nmi_enable_=false;
    nmi_line_=false;
    master_enabled_=false;
}

void TaitoSJAudio::reset(){
    resetAyDevices(true);
    command_=0xff; command_pending_=sem2_=false;
    sample_accum_=samples_generated_=base_=0; ring_.clear();
}

void TaitoSJAudio::softResetDevices(){
    // Sound-command/semaphore latches are driver-level flip-flops and are not
    // cleared by Taito SJ machine_reset().  The AY/DAC devices themselves do
    // receive RESET, while the stream clock/ring continues in the same epoch.
    const u8 command=command_;
    const bool pending=command_pending_, semaphore=sem2_;
    resetAyDevices(false);
    command_=command; command_pending_=pending; sem2_=semaphore;
}
void TaitoSJAudio::mainAyAddress(u8 v){AY& a=ay_[0];a.active=(v>>4)==0;if(a.active)a.addr=v&15;}
void TaitoSJAudio::mainAyData(u8 v){if(ay_[0].active)writeReg(0,ay_[0].addr,v);}
u8 TaitoSJAudio::mainAyRead(){return ay_[0].active?readReg(0,ay_[0].addr):0xff;}
void TaitoSJAudio::soundAyAddress(int c,u8 v){if(c>=1&&c<=3){AY& a=ay_[c];a.active=(v>>4)==0;if(a.active)a.addr=v&15;}}
void TaitoSJAudio::soundAyData(int c,u8 v){if(c>=1&&c<=3&&ay_[c].active)writeReg(c,ay_[c].addr,v);}
u8 TaitoSJAudio::soundAyRead(int c){return (c>=1&&c<=3&&ay_[c].active)?readReg(c,ay_[c].addr):0xff;}
void TaitoSJAudio::updateNmiLine(){
    const bool next=(command_pending_&&nmi_enable_)||sem2_;
    if(next&&!nmi_line_&&nmi_)nmi_();
    nmi_line_=next;
}
void TaitoSJAudio::writeCommand(u8 v){command_=v;command_pending_=true;updateNmiLine();}
u8 TaitoSJAudio::readCommand(){command_pending_=false;updateNmiLine();return command_;}
void TaitoSJAudio::clearCommandBit7(){command_&=0x7f;}
void TaitoSJAudio::writeSemaphore2(u8 v){sem2_=(v&1)!=0;updateNmiLine();}
u8 TaitoSJAudio::flags() const{return static_cast<u8>((command_pending_?8:0)|(sem2_?4:0)|3);}
void TaitoSJAudio::clearSemaphore2(){sem2_=false;updateNmiLine();}
void TaitoSJAudio::restartEnvelope(AY& a){
    // Match the AY-3-8910 envelope state machine used by the hardware: the
    // 4-bit counter always counts down and ATTACK XORs the visible level.
    // This detail matters for the alternate shapes because the endpoint is
    // repeated for one envelope tick at each direction reversal.
    const u8 shape=static_cast<u8>(a.r[13]&0x0f);
    a.envAttack=(shape&0x04)?0x0f:0x00;
    if((shape&0x08)==0){
        a.envHold=true;
        a.envAlternate=a.envAttack!=0;
    }else{
        a.envHold=(shape&0x01)!=0;
        a.envAlternate=(shape&0x02)!=0;
    }
    a.envStep=15;
    a.envHolding=false;
    a.envLevel=a.envStep^a.envAttack;
    a.envCount=0;
}
void TaitoSJAudio::advanceEnvelope(AY& a){
    if(a.envHolding)return;
    --a.envStep;
    if(a.envStep<0){
        if(a.envHold){
            if(a.envAlternate)a.envAttack^=0x0f;
            a.envHolding=true;
            a.envStep=0;
        }else{
            if(a.envAlternate&&(a.envStep&0x10))a.envAttack^=0x0f;
            a.envStep&=0x0f;
        }
    }
    a.envLevel=a.envStep^a.envAttack;
}
void TaitoSJAudio::writeReg(int c,u8 reg,u8 v){
    AY& a=ay_[c]; reg&=15;
    const u8 old=a.r[reg];
    a.r[reg]=v;

    // AY-3-8910 register 7 bits 6/7 gate the two I/O ports.  On the SJ
    // board the external DAC/status/NMI circuitry must only see a port write
    // while that port is configured as an output.  When a port changes from
    // input to output, the already-latched register value appears immediately.
    bool driveA=(a.r[7]&0x40)!=0;
    bool driveB=(a.r[7]&0x80)!=0;
    if(reg==7){
        if(((old^a.r[7])&0x40)!=0){
            const u8 pinValue=driveA?a.r[14]:0xff;
            if(c==1)dac_=pinValue;
            if(c==2)input_status_=pinValue>>4;
        }
        if(((old^a.r[7])&0x80)!=0){
            const u8 pinValue=driveB?a.r[15]:0xff;
            if(c==1)dac_vol_=pinValue;
            if(c==3){nmi_enable_=(pinValue&1)==0;updateNmiLine();}
        }
    }
    if(reg==14&&driveA){
        if(c==1)dac_=v;
        if(c==2)input_status_=v>>4;
    }
    if(reg==15&&driveB){
        if(c==1)dac_vol_=v;
        if(c==3){nmi_enable_=(v&1)==0;updateNmiLine();}
    }
    if(reg==13)restartEnvelope(a);
}
u8 TaitoSJAudio::readReg(int c,u8 reg){
    static const u8 kReadMask[16]={0xff,0x0f,0xff,0x0f,0xff,0x0f,0x1f,0xff,
                                   0x1f,0x1f,0x1f,0xff,0xff,0x0f,0xff,0xff};
    reg&=15;
    u8 value=ay_[c].r[reg];
    // AY I/O pins are externally visible even when configured as outputs;
    // the main-chip callbacks are the two physical DIP switch banks.
    if(c==0&&reg==14){value=dipA_?dipA_():0xff;ay_[0].r[14]=value;}
    if(c==0&&reg==15){value=dipB_?dipB_():0xff;ay_[0].r[15]=value;}
    return static_cast<u8>(value&kReadMask[reg]);
}
int TaitoSJAudio::amp(u8 v){
    // AY-3-8910 measured resistor level normalized to a 0..4095 span. This
    // helper is also useful for regression checks of the physical curve.
    static const int t[16]={0,56,72,94,129,178,240,390,481,788,1091,1448,1935,2452,3245,4095};
    return t[v&15];
}

int TaitoSJAudio::singleAmp(u8 v){
    // The reference legacy-output model does not use the 0..1 normalized
    // curve directly for a separately routed AY pin. build_single_table()
    // applies ((normalized - 0.25) * 0.5), giving -0.125..+0.375. Keep a
    // common 4095-units-per-reference-output scale with the tied 3-D table.
    // sample() removes the fixed level-0 DC term, equivalent to the cabinet
    // audio path being AC-coupled, so a silent chip still produces zero PCM.
    static const int t[16]={-512,-484,-476,-465,-448,-423,-392,-317,-271,-118,33,212,456,714,1111,1536};
    return t[v&15];
}

int TaitoSJAudio::tiedAmp(u8 va,u8 vb,u8 vc,u8 envelopeMask){
    // Taito ties the three channel outputs together on AY chips 1-3.  That is
    // nonlinear: summing three independent volume values is not electrically
    // equivalent.  Build the same compact 3-D resistor network used by the
    // reference AY legacy-output model.  The resulting maximum is 3*4095 so
    // it drops into the existing board gain structure without an arbitrary
    // level change. Envelope-selected level zero keeps the AY pull-up active,
    // which is why envelopeMask is part of the lookup key.
    static const std::array<int,8*16*16*16> table=[](){
        static const double resistors[16]={15950,15350,15090,14760,14275,13620,12890,11370,10600,8590,7190,5985,4820,3945,3017,2345};
        const double rup=800000.0,rdown=8000000.0,load=1000.0;
        std::array<double,8*16*16*16> raw{};
        double mn=std::numeric_limits<double>::max(),mx=0.0;
        for(int e=0;e<8;++e)for(int c=0;c<16;++c)for(int b=0;b<16;++b)for(int a=0;a<16;++a){
            const int n=((a!=0)||(e&1)?1:0)+((b!=0)||(e&2)?1:0)+((c!=0)||(e&4)?1:0);
            double rt=n/rup+3.0/rdown+1.0/load;
            double rw=n/rup;
            rw+=1.0/resistors[a]; rt+=1.0/resistors[a];
            rw+=1.0/resistors[b]; rt+=1.0/resistors[b];
            rw+=1.0/resistors[c]; rt+=1.0/resistors[c];
            const double value=rw/rt;
            const std::size_t idx=(static_cast<std::size_t>(e)<<12)|(static_cast<std::size_t>(c)<<8)|(static_cast<std::size_t>(b)<<4)|a;
            raw[idx]=value; mn=std::min(mn,value); mx=std::max(mx,value);
        }
        std::array<int,8*16*16*16> out{};
        for(std::size_t i=0;i<out.size();++i)out[i]=static_cast<int>(std::lround((raw[i]-mn)/(mx-mn)*(3.0*4095.0)));
        return out;
    }();
    const std::size_t idx=(static_cast<std::size_t>(envelopeMask&7)<<12)|(static_cast<std::size_t>(vc&15)<<8)|(static_cast<std::size_t>(vb&15)<<4)|(va&15);
    return table[idx];
}
double TaitoSJAudio::dacVolume(u8 raw){
    static const double r[8]={680000.0,330000.0,150000.0,82000.0,39000.0,20000.0,10000.0,4700.0};
    const u8 inv=static_cast<u8>(~raw); double on=0.0,full=0.0;
    for(int i=0;i<8;++i){const double g=1.0/r[i];full+=g;if(inv&(1u<<i))on+=g;}
    return full>0.0?on/full:0.0;
}
s16 TaitoSJAudio::sample(){
    // SOUND STOP only gates the final analog path.  AY state continues to run.
    // All generator timing below is integer and follows the native 1.5 MHz/8
    // stream update order: tone, noise, gate, then envelope.
    double mix=0.0;
    for(int c=0;c<4;++c){
        AY& a=ay_[c];

        for(int ch=0;ch<3;++ch){
            int period=((a.r[ch*2+1]&15)<<8)|a.r[ch*2];
            if(period<1)period=1;
            ++a.toneCount[ch];
            while(a.toneCount[ch]>=static_cast<u32>(period)){
                a.toneCount[ch]-=static_cast<u32>(period);
                a.toneDuty[ch]=static_cast<u8>((a.toneDuty[ch]-1)&0x1f);
                a.toneOutput[ch]=static_cast<u8>(a.toneDuty[ch]&1);
            }
        }

        const int noisePeriod=a.r[6]&31;
        if(++a.noiseCount>=noisePeriod){
            a.noiseCount=0;
            a.noisePrescale=!a.noisePrescale;
            if(!a.noisePrescale){
                const u32 feedback=(a.noise^(a.noise>>3))&1u;
                a.noise=(a.noise>>1)|(feedback<<16);
            }
        }
        const bool noise=(a.noise&1)!=0;

        bool gated[3];
        for(int ch=0;ch<3;++ch){
            const bool toneDisabled=(a.r[7]&(1<<ch))!=0;
            const bool noiseDisabled=(a.r[7]&(1<<(ch+3)))!=0;
            gated[ch]=(a.toneOutput[ch]||toneDisabled)&&(noise||noiseDisabled);
        }

        if(!a.envHolding){
            const int ep=(int)a.r[11]|((int)a.r[12]<<8);
            const int threshold=ep*2; // AY-3-8910 m_step = 2 at clock/8 stream rate
            if(++a.envCount>=threshold){
                a.envCount=0;
                advanceEnvelope(a);
            }
        }

        // A gated-off channel falls to level zero rather than the negative of
        // its selected volume. AY0 has three separately mixed outputs; AY1-3
        // have their three physical outputs tied together and therefore use
        // the nonlinear resistor-network lookup above.
        u8 selected[3]; u8 envMask=0;
        for(int ch=0;ch<3;++ch){
            const u8 vr=a.r[8+ch];
            if(vr&0x10)envMask=static_cast<u8>(envMask|(1u<<ch));
            selected[ch]=gated[ch]?((vr&0x10)?static_cast<u8>(a.envLevel):static_cast<u8>(vr&15)):0;
        }
        if(c==0){
            mix+=((singleAmp(selected[0])-singleAmp(0))+(singleAmp(selected[1])-singleAmp(0))+(singleAmp(selected[2])-singleAmp(0)))*0.15;
        }else{
            const double gain=(c==3)?1.0:0.5;
            mix+=tiedAmp(selected[0],selected[1],selected[2],envMask)*gain;
        }
    }

    mix+=((int)dac_-128)*8.0*dacVolume(dac_vol_)*0.15;
    if(!master_enabled_)return 0;
    int v=(int)std::lround(mix*2.2);
    v=std::max(-32768,std::min(32767,v));
    return (s16)v;
}
void TaitoSJAudio::tickMainCycles(int cycles){
    if(cycles<=0)return;
    sample_accum_ += static_cast<u64>(cycles)*3ULL;
    while(sample_accum_>=64ULL){
        sample_accum_-=64ULL;
        ring_.push_back(sample());
        ++samples_generated_;
        if(ring_.size()>187500){for(int i=0;i<4096;++i)ring_.pop_front();base_+=4096;}
    }
}
void TaitoSJAudio::tickSoundCycles(int cycles){
    if(cycles<=0)return;
    // 3 MHz sound Z80 / (1.5 MHz AY master / 8) = exactly 16 T-states
    // per native AY source sample, i.e. four 1/64-phase units per T-state.
    sample_accum_ += static_cast<u64>(cycles)*4ULL;
    while(sample_accum_>=64ULL){
        sample_accum_-=64ULL;
        ring_.push_back(sample());
        ++samples_generated_;
        if(ring_.size()>187500){for(int i=0;i<4096;++i)ring_.pop_front();base_+=4096;}
    }
}
void TaitoSJAudio::copySamplesSince(u64 idx,std::vector<s16>& out,u64& next) const{u64 newest=base_+ring_.size();if(idx<base_)idx=base_;if(idx>newest)idx=newest;out.assign(ring_.begin()+(std::ptrdiff_t)(idx-base_),ring_.end());next=newest;}
}
