#include "Bus.h"
#include "../input/RainbowInput.h"
#include "../audio/RainbowAudio.h"
#include "../cpu/Z80.h"
#include <algorithm>
#include <cstring>
namespace board_rainbowislands {
Bus::Bus():soundbank_(0),sprite_bank_(0),input_(0),audio_(0),z80_(0),unmapped_reads_(0),unmapped_writes_(0),sound_nmi_assertions_(0),sound_reset_assertions_(0){reset();}
void Bus::install(const std::vector<u8>&m,const std::vector<u8>&s){mainrom_=m;soundrom_=s;}
void Bus::reset(){mainram_.fill(0);extraram_.fill(0);soundram_.fill(0);palette_.fill(0);tile_.fill(0);sprite_.fill(0);cchip_.reset();soundbank_=sprite_bank_=0;
 scrollx_raw_[0]=scrollx_raw_[1]=scrolly_raw_[0]=scrolly_raw_[1]=0;
 scrollx_[0]=scrollx_[1]=scrolly_[0]=scrolly_[1]=0;tilectrl_[0]=tilectrl_[1]=0;unmapped_reads_=unmapped_writes_=0;main_mode_=sub_mode_=syt_status_=0;sound_nmi_enabled_=false;sound_reset_asserted_=false;sound_nmi_line_=false;sound_nmi_assertions_=sound_reset_assertions_=0;slave_data_.fill(0);master_data_.fill(0);if(z80_)z80_->setNmiLine(false);}
void Bus::cchipTick(){if(input_)cchip_.tick60(*input_);}

void Bus::updateSoundNmi(){
 const bool asserted=sound_nmi_enabled_&&(syt_status_&3);
 if(asserted&&!sound_nmi_line_)++sound_nmi_assertions_;
 sound_nmi_line_=asserted;
 // RESET dominates the Z80 input pins. Keep the CIU's requested NMI state,
 // but present the line low to the CPU while RESET is asserted. Releasing
 // RESET calls this again, allowing a still-pending request to be observed.
 if(z80_)z80_->setNmiLine(asserted&&!sound_reset_asserted_);
}
void Bus::masterPort(u8 d){main_mode_=d&15;}
void Bus::masterCommWrite(u8 d){d&=15;switch(main_mode_){case 0:slave_data_[0]=d;main_mode_=1;break;case 1:slave_data_[1]=d;main_mode_=2;syt_status_|=1;updateSoundNmi();break;case 2:slave_data_[2]=d;main_mode_=3;break;case 3:slave_data_[3]=d;main_mode_=4;syt_status_|=2;updateSoundNmi();break;case 4:{
 bool asserted=d!=0;
 if(!sound_reset_asserted_&&asserted){
  ++sound_reset_assertions_;
  sound_reset_asserted_=true;
  if(z80_)z80_->resetPreserveCycles();
  updateSoundNmi();
 }else if(sound_reset_asserted_&&!asserted){
  sound_reset_asserted_=false;
  updateSoundNmi();
 }
 break;}default:break;}}
u8 Bus::masterCommRead(){u8 r=0;switch(main_mode_){case 0:r=master_data_[0];main_mode_=1;break;case 1:syt_status_&=~4;r=master_data_[1];main_mode_=2;break;case 2:r=master_data_[2];main_mode_=3;break;case 3:syt_status_&=~8;r=master_data_[3];main_mode_=4;break;case 4:r=syt_status_;break;default:break;}return r;}
void Bus::slavePort(u8 d){sub_mode_=d&15;}
void Bus::slaveCommWrite(u8 d){d&=15;switch(sub_mode_){case 0:master_data_[0]=d;sub_mode_=1;break;case 1:master_data_[1]=d;sub_mode_=2;syt_status_|=4;break;case 2:master_data_[2]=d;sub_mode_=3;break;case 3:master_data_[3]=d;sub_mode_=4;syt_status_|=8;break;case 5:sound_nmi_enabled_=false;updateSoundNmi();break;case 6:sound_nmi_enabled_=true;updateSoundNmi();break;default:break;}}
u8 Bus::slaveCommRead(){u8 r=0;switch(sub_mode_){case 0:r=slave_data_[0];sub_mode_=1;break;case 1:syt_status_&=~1;r=slave_data_[1];sub_mode_=2;updateSoundNmi();break;case 2:r=slave_data_[2];sub_mode_=3;break;case 3:syt_status_&=~2;r=slave_data_[3];sub_mode_=4;updateSoundNmi();break;case 4:r=syt_status_;break;default:break;}return r;}
u8 Bus::mainRead8(u32 a){
 a&=0xffffff;
 if(a<mainrom_.size())return mainrom_[a];
 if(a>=0x10c000&&a<=0x10ffff)return mainram_[a-0x10c000];
 if(a>=0x200000&&a<=0x200fff)return palette_[a-0x200000];
 if(a>=0x201000&&a<=0x203fff)return extraram_[a-0x201000];
 if(a>=0x390000&&a<=0x390003)return (a&1)?(input_?input_->readDSW1():0xfe):0x00;
 if(a>=0x3b0000&&a<=0x3b0003)return (a&1)?(input_?input_->readDSW2():0xbf):0x00;
 if(a>=0x3e0000&&a<=0x3e0001)return 0xff;
 if(a>=0x3e0002&&a<=0x3e0003)return (a&1)?masterCommRead():0xff;
 if(a>=0x800000&&a<=0x8007ff){
  if(!(a&1))return 0;
  return cchip_.read((u16)((a-0x800000)>>1));
 }
 if(a>=0x800800&&a<=0x800fff){
  if(!(a&1))return 0;
  return cchip_.asicRead((u16)((a-0x800800)>>1));
 }
 if(a>=0xc00000&&a<=0xc0ffff)return tile_[a-0xc00000];
 if(a>=0xd00000&&a<=0xd03fff)return sprite_[a-0xd00000];
 unmapped_reads_++;
 return 0xff;
}

void Bus::mainWrite8(u32 a,u8 v){
 a&=0xffffff;
 if(a>=0x10c000&&a<=0x10ffff){mainram_[a-0x10c000]=v;return;}
 if(a>=0x200000&&a<=0x200fff){palette_[a-0x200000]=v;return;}
 if(a>=0x201000&&a<=0x203fff){extraram_[a-0x201000]=v;return;}
 if(a>=0x3a0000&&a<=0x3a0001){if(a&1)sprite_bank_=(v&0xe0)>>5;return;}
 if(a>=0x3c0000&&a<=0x3c0003)return;
 if(a==0x3e0001){masterPort(v);return;}
 if(a==0x3e0003){masterCommWrite(v);return;}
 if(a>=0x800000&&a<=0x8007ff){if(a&1)cchip_.write((u16)((a-0x800000)>>1),v);return;}
 if(a>=0x800800&&a<=0x800fff){
  if(a&1)cchip_.asicWrite((u16)((a-0x800800)>>1),v);
  return;
 }
 if(a>=0xc00000&&a<=0xc0ffff){tile_[a-0xc00000]=v;return;}
 if(a>=0xc20000&&a<=0xc20003){
  const int l=((a-0xc20000)>>1)&1;
  u16& raw=scrolly_raw_[l];
  raw=(a&1)?u16((raw&0xff00)|v):u16((raw&0x00ff)|(u16(v)<<8));
  scrolly_[l]=-s16(raw);
  return;
 }
 if(a>=0xc40000&&a<=0xc40003){
  const int l=((a-0xc40000)>>1)&1;
  u16& raw=scrollx_raw_[l];
  raw=(a&1)?u16((raw&0xff00)|v):u16((raw&0x00ff)|(u16(v)<<8));
  scrollx_[l]=-s16(raw);
  return;
 }
 if(a>=0xc50000&&a<=0xc50003){
  const int n=((a-0xc50000)>>1)&1;
  u16& ctrl=tilectrl_[n];
  ctrl=(a&1)?u16((ctrl&0xff00)|v):u16((ctrl&0x00ff)|(u16(v)<<8));
  return;
 }
 if(a>=0xd00000&&a<=0xd03fff){sprite_[a-0xd00000]=v;return;}
 unmapped_writes_++;
}

u8 Bus::read8(u32 a){return mainRead8(a);}
u16 Bus::read16(u32 a){return (u16(mainRead8(a))<<8)|mainRead8(a+1);}
void Bus::write8(u32 a,u8 v){mainWrite8(a,v);}
void Bus::write16(u32 a,u16 v){mainWrite8(a,v>>8);mainWrite8(a+1,v&255);}

u8 Bus::read8(u16 a){if(a<0x4000)return a<soundrom_.size()?soundrom_[a]:0xff;if(a<0x8000){std::size_t p=0x0c000+(soundbank_&3)*0x4000+(a-0x4000);return p<soundrom_.size()?soundrom_[p]:0xff;}if(a>=0x8000&&a<=0x8fff)return soundram_[a-0x8000];if(a==0x9000)return 0xff;if(a==0x9001)return audio_?audio_->readStatus():0;if(a==0xa001)return slaveCommRead();return 0xff;}
void Bus::write8(u16 a,u8 v){if(a>=0x8000&&a<=0x8fff){soundram_[a-0x8000]=v;return;}if(a==0x9000){if(audio_)audio_->writeAddress(v);return;}if(a==0x9001){if(audio_){audio_->writeData(v);soundbank_=audio_->outputPort()&3;}return;}if(a==0xa000){slavePort(v);return;}if(a==0xa001){slaveCommWrite(v);return;}}
}
