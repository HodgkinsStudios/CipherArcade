#include "SsioBus.h"
#include "../cpu/Z80.h"
#include "../audio/SsioAudio.h"
#include "../input/TapperInput.h"
#include <algorithm>
namespace board_tapper {
SsioBus::SsioBus():cpu_(0),audio_(0),input_(0),status_(0),dividerCount_(0),dividerAccum_(0){rom_.fill(0xff);ram_.fill(0);latch_.fill(0);}
void SsioBus::connect(Z80*c,SsioAudio*a,TapperInput*i){cpu_=c;audio_=a;input_=i;}
bool SsioBus::installROM(const std::vector<u8>& r){if(r.size()!=0x4000)return false;std::copy(r.begin(),r.end(),rom_.begin());return true;}
void SsioBus::reset(bool cold){if(cold)ram_.fill(0);latch_.fill(0);status_=0;dividerCount_=0;dividerAccum_=0;if(cpu_)cpu_->clearIrq();}
void SsioBus::advanceCpuCycles(int n){dividerAccum_+=n;while(dividerAccum_>=40){dividerAccum_-=40;dividerCount_=(dividerCount_+1)&0x7f;if((dividerCount_&0x3f)==0&&cpu_){if(dividerCount_&0x40)cpu_->requestIrq(0xff);else cpu_->clearIrq();}}}
u8 SsioBus::read8(u16 a){if(a<0x4000)return rom_[a];if(a>=0x8000&&a<=0x8fff)return ram_[a&0x3ff];if(a>=0x9000&&a<=0x9fff)return latch_[a&3];if(a>=0xa000&&a<=0xafff)return (a&3)==1&&audio_?audio_->ayRead(0):0xff;if(a>=0xb000&&a<=0xbfff)return (a&3)==1&&audio_?audio_->ayRead(1):0xff;if(a>=0xe000&&a<=0xefff){dividerCount_=0;if(cpu_)cpu_->clearIrq();return 0xff;}if(a>=0xf000)return input_?input_->readSoundDIP():0xff;return 0xff;}
void SsioBus::write8(u16 a,u8 v){if(a>=0x8000&&a<=0x8fff){ram_[a&0x3ff]=v;return;}if(a>=0xa000&&a<=0xafff&&audio_){switch(a&3){case 0:audio_->ayAddress(0,v);break;case 2:audio_->ayData(0,v);break;}return;}if(a>=0xb000&&a<=0xbfff&&audio_){switch(a&3){case 0:audio_->ayAddress(1,v);break;case 2:audio_->ayData(1,v);break;}return;}if(a>=0xc000&&a<=0xcfff){status_=v;return;}}
}
