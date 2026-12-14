#include "PacmanAudio.h"
#include <algorithm>
namespace board_pacmania {
PacmanAudio::PacmanAudio():ym_resample_phase_(0),ym_prev_l_(0),ym_prev_r_(0),ym_curr_l_(0),ym_curr_r_(0),ring_(192000),start_(0),count_(0),base_(0),generated_(0){reset();}
void PacmanAudio::reset(){for(std::size_t i=0;i<v_.size();i++)v_[i]=Voice();dac_[0]=dac_[1]=0x80;dac_gain_[0]=dac_gain_[1]=1;ym_.reset();ym_resample_phase_=0;ym_prev_l_=ym_prev_r_=ym_curr_l_=ym_curr_r_=0;start_=count_=0;base_=generated_=0;}
void PacmanAudio::setDac(int channel,u8 value){if(channel>=0&&channel<2)dac_[channel]=value;}
void PacmanAudio::setDacGain(u8 p2){dac_gain_[0]=(((p2>>2)&1)<<1)|(p2&1);dac_gain_[1]=(((p2>>4)&1)<<1)|((p2>>3)&1);dac_gain_[0]++;dac_gain_[1]++;}
void PacmanAudio::ymWrite(u8 reg,u8 data){ym_.write(reg,data);}
void PacmanAudio::ymCsmTrigger(){ym_.csmTrigger();}
u8 PacmanAudio::cus30RegisterRead(int off,u8 stored)const{if(off>=0x100&&off<0x140&&((off&7)==5)){int ch=(off-0x100)>>3;return static_cast<u8>((v_[ch].counter>>19)&0x1f);}return stored;}
PacmanAudio::StereoFrame PacmanAudio::sampleOne(const std::array<u8,0x400>& r){
    int left=0,right=0;
    for(int ch=0;ch<8;ch++){
        int o=0x100+ch*8;int lv=r[o]&15,rv=r[o+4]&15;
        u32 freq=((r[o+1]&15)<<16)|(r[o+2]<<8)|r[o+3];int wave=(r[o+1]>>4)&15;
        bool noise=(r[0x100+((ch+7)&7)*8+4]&0x80)!=0; // previous channel reg4 controls this channel's noise
        if(noise){
            // The CUS30 core only advances a muted noise voice when it is
            // actually mixed.  This preserves the phase/noise state across
            // a zero-volume interval just like the reference device.
            if(lv||rv){
                int f=freq&0xff;int holdTime=8;
                const int raw=v_[ch].noiseState?7:-7;
                // CUS30 noise output is intentionally half-volume: the original
                // device path multiplies +/-7 by (volume >> 1), not full volume.
                left+=raw*(lv>>1);
                right+=raw*(rv>>1);
                if(v_[ch].noiseHold>0)v_[ch].noiseHold--;
                else{
                    v_[ch].noiseHold=holdTime;v_[ch].noiseCounter+=static_cast<u32>(f<<4);
                    int cnt=v_[ch].noiseCounter>>12;v_[ch].noiseCounter&=0xfff;
                    while(cnt--){if((v_[ch].noiseSeed+1)&2)v_[ch].noiseState^=1;if(v_[ch].noiseSeed&1)v_[ch].noiseSeed^=0x28000;v_[ch].noiseSeed>>=1;}
                }
            }
        }else if(lv||rv){
            // There are sixteen packed 32-sample waveforms in the 256-byte
            // CUS30 wave RAM.  Counter advancement is tied to active mixing;
            // a fully muted voice keeps its phase.
            int pos=(v_[ch].counter>>19)&31;int wp=wave*32+pos;u8 packed=r[(wp>>1)&0xff];
            int nib=(wp&1)?(packed&0x0f):(packed>>4);const int raw=nib-8;v_[ch].counter+=freq;
            left+=raw*lv;
            right+=raw*rv;
        }
    }

    // Match System 1's MAME-equivalent route gains in signed 16-bit space.
    // CUS30: raw / (128*8) then 0.5 route => x16.
    // DAC: unsigned 8-bit maps to (code-128)/128, gain=(step/4), 0.5 route => x32*step.
    left*=16;right*=16;
    const int dac=((static_cast<int>(dac_[0])-128)*dac_gain_[0]+(static_cast<int>(dac_[1])-128)*dac_gain_[1])*32;
    left+=dac;right+=dac;

    static const u64 YmDenom=static_cast<u64>(192000)*Ym2151Synth::ClockDivider;
    ym_resample_phase_+=Ym2151Synth::ClockHz;
    while(ym_resample_phase_>=YmDenom){
        ym_resample_phase_-=YmDenom;
        ym_prev_l_=ym_curr_l_;ym_prev_r_=ym_curr_r_;
        ym_.generate(ym_curr_l_,ym_curr_r_);
    }
    const int ymL=ym_prev_l_+static_cast<int>((static_cast<s64>(ym_curr_l_-ym_prev_l_)*static_cast<s64>(ym_resample_phase_))/static_cast<s64>(YmDenom));
    const int ymR=ym_prev_r_+static_cast<int>((static_cast<s64>(ym_curr_r_-ym_prev_r_)*static_cast<s64>(ym_resample_phase_))/static_cast<s64>(YmDenom));
    // YM2151/YM3012 is routed at 0.5 to the corresponding stereo side.
    left+=ymL/2;right+=ymR/2;
    left=std::max(-32768,std::min(32767,left));right=std::max(-32768,std::min(32767,right));
    return StereoFrame(static_cast<s16>(left),static_cast<s16>(right));
}

void PacmanAudio::tickCus30(const std::array<u8,0x400>& ram,int samples){
    for(int i=0;i<samples;i++){
        StereoFrame f=sampleOne(ram);
        if(count_<ring_.size()){ring_[(start_+count_)%ring_.size()]=f;count_++;}
        else{ring_[start_]=f;start_=(start_+1)%ring_.size();base_++;}
        generated_++;
    }
}
void PacmanAudio::copySamplesSince(u64 idx,std::vector<s16>& out,u64& next)const{
    if(idx<base_) idx=base_;
    if(idx>generated_) idx=generated_;
    std::size_t skip=static_cast<std::size_t>(idx-base_);std::size_t n=count_>skip?count_-skip:0;
    out.resize(n*2);
    for(std::size_t i=0;i<n;i++){
        const StereoFrame& f=ring_[(start_+skip+i)%ring_.size()];out[i*2]=f.left;out[i*2+1]=f.right;
    }
    next=generated_;
}
}
