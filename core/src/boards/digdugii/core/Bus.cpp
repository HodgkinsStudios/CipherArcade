// Created by Jacob Hodgkins

#include "Bus.h"
namespace board_digdugii {
DigDug2Bus::DigDug2Bus(Namco15xxAudio&a,DigDug2Input&i):audio_(a),input_(i),io0_(NamcoIO::Type58,i,true),io1_(NamcoIO::Type56,i,false),rom_(nullptr),mainEp_(*this,true),subEp_(*this,false){reset();}
void DigDug2Bus::reset(){videoRam_.fill(0);workRam_.fill(0);soundMem_.fill(0);latch_.fill(false);scroll_=0;flip_=false;mainIrqMask_=subIrqMask_=false;mainIrqAsserted_=subIrqAsserted_=false;subReset_=true;mainEp_.setCycle(0);subEp_.setCycle(0);io0_.resetDevice();io1_.resetDevice();io0_.setReset(true);io1_.setReset(true);audio_.setEnabled(false);}
void DigDug2Bus::assertVBlankIRQs(){if(mainIrqMask_)mainIrqAsserted_=true;if(subIrqMask_)subIrqAsserted_=true;}
void DigDug2Bus::writeLatch(u16 off,u64 cycle){int bit=(off>>1)&7;bool value=(off&1)!=0;latch_[bit]=value;switch(bit){case 0:subIrqMask_=value;if(!value)subIrqAsserted_=false;break;case 1:mainIrqMask_=value;if(!value)mainIrqAsserted_=false;break;case 2:flip_=value;break;case 3:audio_.setEnabledAt(value,cycle);break;case 4:io0_.setReset(!value);io1_.setReset(!value);break;case 5:subReset_=!value;break;default:break;}}
u8 DigDug2Bus::readMain(u16 a){if(a<0x1000)return videoRam_[a];if(a>=0x1000&&a<=0x27ff)return workRam_[a-0x1000];if(a>=0x4000&&a<=0x43ff){u16 o=a-0x4000;return o<0x40?audio_.readRegister(static_cast<u8>(o)):soundMem_[o];}if(a>=0x4800&&a<=0x480f)return io0_.read(a-0x4800);if(a>=0x4810&&a<=0x481f)return io1_.read(a-0x4810);if(a>=0x8000&&rom_)return rom_->mainCpu[a];return 0xff;}
void DigDug2Bus::writeMain(u16 a,u8 v,u64 cycle){if(a<0x1000){videoRam_[a]=v;return;}if(a>=0x1000&&a<=0x27ff){workRam_[a-0x1000]=v;return;}if(a>=0x3800&&a<=0x3fff){scroll_=static_cast<u8>((a-0x3800)>>3);return;}if(a>=0x4000&&a<=0x43ff){u16 o=a-0x4000;if(o<0x40)audio_.writeRegisterAt(static_cast<u8>(o),v,cycle);else soundMem_[o]=v;return;}if(a>=0x4800&&a<=0x480f){io0_.write(a-0x4800,v);return;}if(a>=0x4810&&a<=0x481f){io1_.write(a-0x4810,v);return;}if(a>=0x5000&&a<=0x500f){writeLatch(a-0x5000,cycle);return;}/* Dig Dug II disables watchdog writes at 0x8000; reads still hit ROM. */}
u8 DigDug2Bus::readSub(u16 a){if(a<=0x03ff){return a<0x40?audio_.readRegister(static_cast<u8>(a)):soundMem_[a];}if(a>=0xe000&&rom_)return rom_->subCpu[a];return 0xff;}
void DigDug2Bus::writeSub(u16 a,u8 v,u64 cycle){if(a<=0x03ff){if(a<0x40)audio_.writeRegisterAt(static_cast<u8>(a),v,cycle);else soundMem_[a]=v;return;}if(a>=0x2000&&a<=0x200f){writeLatch(a-0x2000,cycle);return;}}
}
