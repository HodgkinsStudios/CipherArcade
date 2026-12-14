// Created by Jacob Hodgkins
#include "SuperPacAudio.h"
#include <algorithm>
namespace board_pacpal {namespace{const std::size_t CAP=192000;}
SuperPacAudio::SuperPacAudio():ring_(CAP){wave_.fill(0);reset();}
void SuperPacAudio::reset(){enabled_=false;regs_.fill(0);for(auto&v:voices_){v.frequency=v.counter=0;v.waveform=v.volume=0;}waveReady_=false;activeMask_=0;cycleRem_=0;generated_=base_=0;start_=count_=0;}
void SuperPacAudio::setWaveformPROM(const std::vector<u8>&p){wave_.fill(0);for(std::size_t i=0;i<p.size()&&i<256;++i)wave_[i]=s8(int(p[i]&15)-8);waveReady_=p.size()>=256;}
void SuperPacAudio::rebuild(int ch){SuperPacVoice&v=voices_[ch];v.volume=regs_[ch*8+3]&15;v.frequency=u32(regs_[ch*8+4])|(u32(regs_[ch*8+5])<<8)|(u32(regs_[ch*8+6]&15)<<16);v.waveform=(regs_[ch*8+6]>>4)&7;if(v.volume)activeMask_|=u8(1u<<ch);else activeMask_&=u8(~(1u<<ch));}
void SuperPacAudio::writeRegister(u8 i,u8 v){
 i&=63;if(regs_[i]==v)return;regs_[i]=v;const int ch=i>>3;
 if((i&7)==2)voices_[ch].counter=(voices_[ch].counter&0x3ffffu)|((u32(v)&0x1f)<<18);
 // Registers outside the voice parameters still live in shared RAM, but no
 // derived voice state needs rebuilding for them.
 if((i&7)>=3&&((i&7)<=6))rebuild(ch);
}
s16 SuperPacAudio::sample(){if(!enabled_||!waveReady_||!activeMask_)return 0;int mix=0;for(unsigned ch=0;ch<8;++ch){if(!(activeMask_&(1u<<ch)))continue;SuperPacVoice&v=voices_[ch];const unsigned pos=(v.counter>>18)&31;mix+=int(wave_[(unsigned(v.waveform)<<5)|pos])*int(v.volume);v.counter+=v.frequency;}int x=mix*32;if(x>32767)x=32767;if(x<-32768)x=-32768;return s16(x);}
void SuperPacAudio::append(s16 s){if(count_==CAP){start_+=4096;if(start_>=CAP)start_-=CAP;count_-=4096;base_+=4096;}std::size_t pos=start_+count_;if(pos>=CAP)pos-=CAP;ring_[pos]=s;++count_;}
void SuperPacAudio::generate(unsigned n){while(n--){append(sample());++generated_;}}
void SuperPacAudio::copySamplesSince(u64 idx,std::vector<s16>&out,u64&next)const{out.clear();const u64 newest=base_+count_;if(idx<base_)idx=base_;if(idx>newest)idx=newest;const std::size_t off=std::size_t(idx-base_),n=count_-off;out.reserve(n);if(n){std::size_t pos=start_+off;if(pos>=CAP)pos-=CAP;const std::size_t first=std::min(n,CAP-pos);out.insert(out.end(),ring_.begin()+pos,ring_.begin()+pos+first);if(first<n)out.insert(out.end(),ring_.begin(),ring_.begin()+(n-first));}next=newest;}
}
