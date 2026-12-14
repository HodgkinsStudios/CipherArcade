#include "OkiM6295.h"
#include <algorithm>
namespace board_saintdragon {
static const int kSteps[49]={16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552};
static const int kIndex[8]={-1,-1,-1,-1,2,4,6,8};
static const int kVol[16]={32,22,16,11,8,6,4,3,2,0,0,0,0,0,0,0};
OkiM6295::OkiM6295(){reset();}
void OkiM6295::reset(){
    // MAME's MSM6295 device_reset stops all voices but deliberately leaves the
    // first-byte command latch alone. pending_sample_ starts at -1 on cold
    // construction and therefore also persists across board reset here.
    for(auto&v:voices_)v=Voice();
    mixed_output_=0;
}
void OkiM6295::recomputeOutput(){
    // MAME accumulates all voices before the board's route gain. Cache that
    // chip output because it changes only on a command/reset or ADPCM nibble,
    // not at the much higher 192 kHz host sampling cadence.
    s32 mix=0;
    for(const auto&v:voices_)if(v.active||v.release_pending)mix+=(v.signal<<4)*v.volume/32;
    mixed_output_=mix;
}
u8 OkiM6295::status()const{u8 s=0xf0;for(int i=0;i<4;++i)if(voices_[i].active)s|=1u<<i;return s;}
void OkiM6295::startVoice(int vi,int sample,int vol){if(!rom_||sample<0||sample>127||vi<0||vi>=4||voices_[vi].active)return;std::size_t t=static_cast<std::size_t>(sample)*8;if(t+5>=rom_->size())return;u32 start=(((*rom_)[t]<<16)|((*rom_)[t+1]<<8)|(*rom_)[t+2])&0x3ffffu;u32 stop=(((*rom_)[t+3]<<16)|((*rom_)[t+4]<<8)|(*rom_)[t+5])&0x3ffffu;if(start>=rom_->size()||stop>=rom_->size()||start>=stop)return;Voice&v=voices_[vi];v=Voice();v.active=true;v.pos=start;v.end=stop;v.high=true;v.volume=kVol[vol&15];}
void OkiM6295::write(u8 d){if(pending_sample_>=0){int mask=(d>>4)&15;for(int v=0;v<4;++v)if(mask&(1<<v))startVoice(v,pending_sample_,d&15);pending_sample_=-1;recomputeOutput();return;}if(d&0x80){pending_sample_=d&0x7f;return;}int stop=(d>>3)&15;for(int v=0;v<4;++v)if(stop&(1<<v)){voices_[v].active=false;voices_[v].release_pending=false;}recomputeOutput();}
int OkiM6295::decodeNibble(Voice&v,u8 n){int step=kSteps[v.step],diff=step>>3;if(n&1)diff+=step>>2;if(n&2)diff+=step>>1;if(n&4)diff+=step;v.signal+=(n&8)?-diff:diff;v.signal=std::max(-2048,std::min(2047,v.signal));v.step=std::max(0,std::min(48,v.step+kIndex[n&7]));return v.signal;}
void OkiM6295::clockNibble(){
    if(!rom_)return;
    bool changed=false;
    for(auto&v:voices_){
        // When the final nibble is decoded the hardware/MAME output contains
        // that sample for one complete ADPCM sample interval even though the
        // voice's busy bit becomes clear. Drop the held DAC value on the next
        // nibble boundary, not on the same boundary that decoded it.
        if(!v.active){if(v.release_pending){v.release_pending=false;changed=true;}continue;}
        if(v.pos>v.end||v.pos>=rom_->size()){v.active=false;v.release_pending=false;changed=true;continue;}
        const u8 b=(*rom_)[v.pos];
        const u8 n=v.high?(b>>4):(b&15);
        decodeNibble(v,n);changed=true;
        if(v.high)v.high=false;
        else{
            v.high=true;++v.pos;
            if(v.pos>v.end){v.active=false;v.release_pending=true;}
        }
    }
    if(changed)recomputeOutput();
}
}
