// Created by Jacob Hodgkins
#include "Bus.h"
#include "../rom/RomSet.h"
#include "../audio/SuperPacAudio.h"
#include "../input/SuperPacInput.h"
namespace board_superpacman {
Bus::Bus():rom_(0),mainRom_(0),subRom_(0),audio_(0),input_(0),mainCpu_(0),subCpu_(0){reset();}
void Bus::connect(const RomSet*r,SuperPacAudio*a,SuperPacInput*i,M6809*m,M6809*s){rom_=r;mainRom_=r?r->mainRom().data():0;subRom_=r?r->subRom().data():0;audio_=a;input_=i;mainCpu_=m;subCpu_=s;}
void Bus::reset(){video_.fill(0);work_.fill(0);sound_.fill(0);io0_.reset();io1_.reset();dip_select_=false;main_irq_=sub_irq_=flip_=sound_enable_=false;io_reset_=true;sub_reset_=true;watchdog_writes_=0;if(audio_)audio_->setEnabled(false);if(mainCpu_)mainCpu_->setIRQ(false);if(subCpu_){subCpu_->setIRQ(false);subCpu_->setResetLine(true);}}
void Bus::softReset(){
 // MAME's watchdog schedules a machine soft reset. Plain board RAM, the
 // driver flip state, the 74157 select state and 15XX register/voice state
 // are not power-cycled by that reset. Device/latch state is reset.
 io0_.deviceReset();io1_.deviceReset();
 main_irq_=sub_irq_=sound_enable_=false;io_reset_=true;sub_reset_=true;
 if(audio_)audio_->setEnabled(false);
 if(mainCpu_)mainCpu_->setIRQ(false);
 if(subCpu_){subCpu_->setIRQ(false);subCpu_->setResetLine(true);}
}
void Bus::soundWrite(unsigned o,u8 v){o&=0x3ff;sound_[o]=v;if(audio_&&o<0x40)audio_->writeRegister(u8(o),v);}
u8 Bus::cpuRead(bool sub,u16 a){
 if(!rom_)return 0xff;
 if(sub){if(a<0x400)return sound_[a];if(a>=0xe000)return subRom_[a];return 0xff;}
 if(a>=0xa000)return mainRom_[a];
 if(a<0x0800)return video_[a];
 if(a<0x2000)return work_[a-0x0800];
 if(a==0x2000){flip_=true;return 0xff;}
 if(a>=0x4000&&a<0x4400)return sound_[a-0x4000];
 if(a>=0x4800&&a<0x4810)return io0_.read(a-0x4800);
 if(a>=0x4810&&a<0x4820)return io1_.read(a-0x4810);
 return 0xff;
}
void Bus::latchWrite(u16 o){const int bit=(o>>1)&7;const bool v=(o&1)!=0;switch(bit){
 case 0:sub_irq_=v;if(!v&&subCpu_)subCpu_->setIRQ(false);break;
 case 1:main_irq_=v;if(!v&&mainCpu_)mainCpu_->setIRQ(false);break;
 case 2:break; // Super Pac-Man's flip control is the separate 0x2000 register.
 case 3:sound_enable_=v;if(audio_)audio_->setEnabled(v);break;
 case 4:{const bool next=!v;if(next!=io_reset_){io_reset_=next;if(io_reset_){io0_.resetLineAsserted();io1_.resetLineAsserted();}}break;}
 case 5:sub_reset_=!v;if(subCpu_)subCpu_->setResetLine(sub_reset_);break;
 default:break;
 }}
void Bus::cpuWrite(bool sub,u16 a,u8 v){
 if(sub){if(a<0x400){soundWrite(a,v);return;}if(a>=0x2000&&a<0x2010){latchWrite(a-0x2000);return;}return;}
 if(a<0x0800){video_[a]=v;return;}
 if(a<0x2000){work_[a-0x0800]=v;return;}
 if(a==0x2000){flip_=(v&1)!=0;return;}
 if(a>=0x4000&&a<0x4400){soundWrite(a-0x4000,v);return;}
 if(a>=0x4800&&a<0x4810){io0_.write(a-0x4800,v);return;}
 if(a>=0x4810&&a<0x4820){io1_.write(a-0x4810,v);return;}
 if(a>=0x5000&&a<0x5010){latchWrite(a-0x5000);return;}
 if(a==0x8000){++watchdog_writes_;return;}
}
void Bus::runCustomIO(){if(io_reset_||!input_)return;io0_.run(*input_,false,dip_select_);io1_.run(*input_,true,dip_select_);}
}
