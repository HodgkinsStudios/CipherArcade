#include "Bus.h"
#include "Z80DMA.h"
#include "../video/MarioVideo.h"
#include "../audio/MarioAudio.h"
#include "../input/MarioInput.h"
#include "../cpu/Z80.h"
#include <algorithm>
#include <fstream>
namespace board_mariobros {
Bus::Bus():video_(0),audio_(0),input_(0),dma_(0),cpu_(0){rom_.fill(0xff);powerOnReset();}
void Bus::connect(MarioVideo*v,MarioAudio*a,MarioInput*i,Z80DMA*d,Z80*c){video_=v;audio_=a;input_=i;dma_=d;cpu_=c;}
void Bus::powerOnReset(){ram_.fill(0);nvram_.fill(0);sprite_ram_.fill(0);video_ram_.fill(0);output_latch_.fill(0);nmi_mask_=false;coin1_pulses_=coin2_pulses_=0;if(video_)video_->reset();if(dma_)dma_->reset();}
void Bus::reset(){output_latch_.fill(0);nmi_mask_=false;if(video_){video_->setGfxBank(false);video_->setPaletteBank(false);video_->setFlipScreen(false);video_->setScroll(0);}if(dma_){dma_->reset();dma_->setReady(false);}}
bool Bus::installProgramROM(const std::vector<u8>&r){if(r.size()!=rom_.size())return false;std::copy(r.begin(),r.end(),rom_.begin());return true;}

bool Bus::loadNvram(const std::string& path){
    std::ifstream in(path.c_str(),std::ios::binary);
    if(!in) return false;
    std::array<u8,0x800> tmp;
    in.read(reinterpret_cast<char*>(tmp.data()),static_cast<std::streamsize>(tmp.size()));
    if(in.gcount()!=static_cast<std::streamsize>(tmp.size())) return false;
    char extra=0; if(in.read(&extra,1)) return false;
    nvram_=tmp; return true;
}
bool Bus::saveNvram(const std::string& path) const{
    std::ofstream out(path.c_str(),std::ios::binary|std::ios::trunc);
    if(!out) return false;
    out.write(reinterpret_cast<const char*>(nvram_.data()),static_cast<std::streamsize>(nvram_.size()));
    return !!out;
}
u8 Bus::readDecoded(u16 a)const{
    if(a<=0x5fff)return rom_[a];
    if(a>=0x6000&&a<=0x67ff)return ram_[a-0x6000];
    if(a>=0x6800&&a<=0x6fff)return nvram_[a-0x6800];
    if(a>=0x7000&&a<=0x73ff)return sprite_ram_[a-0x7000];
    if(a>=0x7400&&a<=0x77ff)return video_ram_[a-0x7400];
    if(a==0x7c00&&input_)return input_->readIN0();
    if(a==0x7c80&&input_)return input_->readIN1();
    if(a==0x7f80&&input_)return input_->readDSW();
    if(a>=0xf000)return rom_[a];
    return 0xff;
}
void Bus::writeDecoded(u16 a,u8 v){
    if(a>=0x6000&&a<=0x67ff){ram_[a-0x6000]=v;return;}
    if(a>=0x6800&&a<=0x6fff){nvram_[a-0x6800]=v;return;}
    if(a>=0x7000&&a<=0x73ff){sprite_ram_[a-0x7000]=v;return;}
    if(a>=0x7400&&a<=0x77ff){video_ram_[a-0x7400]=v;return;}
    if(a==0x7c00){if(audio_)audio_->walkPulse(0);return;}
    if(a==0x7c80){if(audio_)audio_->walkPulse(1);return;}
    if(a==0x7d00){if(video_)video_->setScroll(v);return;}
    if(a==0x7e00){if(audio_)audio_->writeTune(v);return;}
    if(a>=0x7e80&&a<=0x7e87){const int bit=a&7;const u8 next=v&1,prev=output_latch_[bit];output_latch_[bit]=next;switch(bit){case 0:if(video_)video_->setGfxBank(next!=0);break;case 2:if(video_)video_->setFlipScreen(next!=0);break;case 3:if(video_)video_->setPaletteBank(next!=0);break;case 4:nmi_mask_=next!=0;if(!nmi_mask_&&cpu_)cpu_->clearNmi();break;case 5:if(dma_)dma_->setReady(next!=0);break;case 6:if(!prev&&next)++coin2_pulses_;break;case 7:if(!prev&&next)++coin1_pulses_;break;default:break;}return;}
    if(a>=0x7f00&&a<=0x7f07){if(audio_)audio_->sampleTrigger(a&7,v);return;}
}
u8 Bus::read8(u16 a){return readDecoded(a);} void Bus::write8(u16 a,u8 v){writeDecoded(a,v);}
u8 Bus::ioRead(u16 p){return ((p&0xff)==0&&dma_)?dma_->readPort():0xff;}
void Bus::ioWrite(u16 p,u8 v){if((p&0xff)==0&&dma_)dma_->writePort(v);}
}
