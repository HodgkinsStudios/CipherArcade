#include "McrBus.h"
#include "../input/TapperInput.h"
#include "../video/McrVideo.h"
#include "SsioBus.h"
#include "../cpu/Z80.h"
#include "Z80CTC.h"
#include <algorithm>
namespace board_tapper {
McrBus::McrBus():input_(0),video_(0),ssio_(0),cpu_(0),ctc_(0),cocktailFlip_(false),watchdogWrites_(0){rom_.fill(0xff);nvram_.fill(0xff);sram_.fill(0);vram_.fill(0);}
void McrBus::connect(TapperInput*i,McrVideo*v,SsioBus*s,Z80*c,Z80CTC*t,const std::function<void()>&sync){input_=i;video_=v;ssio_=s;cpu_=c;ctc_=t;soundSync_=sync;}
bool McrBus::installROM(const std::vector<u8>& r){if(r.size()!=0xe000)return false;std::copy(r.begin(),r.end(),rom_.begin());return true;}
void McrBus::reset(bool cold){
    // The E000-E7FF RAM is battery-backed on the 91490 CPU board.  A machine
    // reset or power cycle clears volatile video/sprite state, not NVRAM.
    if(cold){sram_.fill(0);vram_.fill(0);}
    cocktailFlip_=false;watchdogWrites_=0;
}
bool McrBus::loadNvram(const u8* data,std::size_t size){
    if(!data||size!=nvram_.size())return false;
    std::copy(data,data+size,nvram_.begin());
    return true;
}
u8 McrBus::read8(u16 a){if(a<0xe000)return rom_[a];if(a<0xe800)return nvram_[a-0xe000];if(a>=0xe800&&a<=0xebff)return sram_[(a-0xe800)&0x1ff];if(a>=0xf000&&a<=0xf7ff)return vram_[a-0xf000];return 0xff;}
void McrBus::write8(u16 a,u8 v){if(a>=0xe000&&a<0xe800){nvram_[a-0xe000]=v;return;}if(a>=0xe800&&a<=0xebff){sram_[(a-0xe800)&0x1ff]=v;return;}if(a>=0xf000&&a<=0xf7ff){vram_[a-0xf000]=v;return;}if(a>=0xf800){if(video_)video_->paletteWrite((u8)((a-0xf800)&0x7f),v);return;}}
u8 McrBus::ioRead(u16 pp){u8 p=(u8)pp;u8 base=p&0x07;if((p&0xe0)==0 && (p&0x07)<=4){switch(base){case 0:return input_?input_->readIP0():0xff;case 1:return input_?input_->readIP1():0xff;case 2:return input_?input_->readIP2():0xff;case 3:return input_?input_->readIP3():0xff;case 4:return input_?input_->readIP4():0xff;}}if((p&0xe7)==0x07){if(soundSync_)soundSync_();return ssio_?ssio_->status():0xff;}if(p>=0xf0&&p<=0xf3)return ctc_?ctc_->read(p&3):0xff;return 0xff;}
void McrBus::ioWrite(u16 pp,u8 v){u8 p=(u8)pp;if(p<=3){cocktailFlip_=(v&0x40)!=0;return;}if(p>=0x1c&&p<=0x1f){if(soundSync_)soundSync_();if(ssio_)ssio_->writeLatch(p-0x1c,v);return;}if(p==0xe0){++watchdogWrites_;return;}if(p==0xe8)return;if(p>=0xf0&&p<=0xf3){if(ctc_)ctc_->write(p&3,v);updateIrq();return;}}
void McrBus::updateIrq(){if(!cpu_||!ctc_)return;if(ctc_->irqLine())cpu_->requestIrq(0);else cpu_->clearIrq();}
u8 McrBus::interruptAcknowledge(u8){u8 v=ctc_?ctc_->acknowledge():0xff;updateIrq();return v;}
void McrBus::interruptRetired(){if(ctc_)ctc_->reti();updateIrq();}
}
