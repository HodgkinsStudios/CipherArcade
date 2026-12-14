#include "Bus.h"
#include "../audio/BubbleAudio.h"
#include "../input/BubbleInput.h"
#include "../video/BubbleVideo.h"
#include "../cpu/Z80.h"
#include "../cpu/M6801U4.h"
#include <algorithm>
namespace board_bubblebobble {
Bus::Bus(Role r):role_(r),root_(this),video_(0),audio_(0),input_(0),maincpu_(0),subcpu_(0),soundcpu_(0),mcu_(0){main_rom_.fill(0xff);sub_rom_.fill(0xff);sound_rom_.fill(0xff);powerOnReset();}
void Bus::attachRoot(Bus* r){root_=r?r:this;}
void Bus::connect(BubbleVideo* v,BubbleAudio* a,BubbleInput* i,Z80* m,Z80* s,Z80* snd){video_=v;audio_=a;input_=i;maincpu_=m;subcpu_=s;soundcpu_=snd;}
void Bus::powerOnReset(){
 if(root_!=this)return;
 video_ram_.fill(0);
 object_ram_.fill(0);
 shared_ram_.fill(0);
 palette_ram_.fill(0);
 mcu_ram_.fill(0);
 sound_ram_.fill(0);
 reset();
 watchdog_vblanks_=0;
}
void Bus::reset(){if(root_!=this){root_->reset();return;}bank_control_=0;watchdog_vblanks_=0;sound_latch_=sound_to_main_latch_=0;sub_released_=false;sound_released_=true;mcu_enabled_=video_enabled_=flip_screen_=sound_nmi_enabled_=sound_nmi_line_=main_to_sound_pending_=sound_to_main_pending_=false;mcu_port1_out_=mcu_port2_out_=mcu_port3_out_=mcu_port4_out_=0;mcu_port3_in_=0;if(mcu_)mcu_->setReset(true);if(video_){video_->setEnabled(false);video_->setFlipScreen(false);}}
bool Bus::installROMs(const std::vector<u8>& m,const std::vector<u8>& s,const std::vector<u8>& a){if(root_!=this)return false;if(m.size()!=main_rom_.size()||s.size()!=sub_rom_.size()||a.size()!=sound_rom_.size())return false;std::copy(m.begin(),m.end(),main_rom_.begin());std::copy(s.begin(),s.end(),sub_rom_.begin());std::copy(a.begin(),a.end(),sound_rom_.begin());return true;}
bool Bus::subReleased()const{return b().sub_released_;}bool Bus::soundReleased()const{return b().sound_released_;}bool Bus::mcuEnabled()const{return b().mcu_enabled_;}
u8 Bus::read8(u16 a){return role_==Main?readMain(a):(role_==Sub?readSub(a):readSound(a));}
void Bus::write8(u16 a,u8 v){if(role_==Main)writeMain(a,v);else if(role_==Sub)writeSub(a,v);else writeSound(a,v);}
u8 Bus::interruptAcknowledge(u8 requested){if(role_==Main)return b().mcu_ram_[0];return requested;}
u8 Bus::readMain(u16 a){Bus& q=b();if(a<0x8000)return q.main_rom_[a];if(a<0xc000){unsigned bank=(q.bank_control_^4u)&7u;unsigned off=0x10000u+bank*0x4000u+(a-0x8000u);return off<q.main_rom_.size()?q.main_rom_[off]:0xff;}if(a<0xdd00)return q.video_ram_[a-0xc000];if(a<0xe000)return q.object_ram_[a-0xdd00];if(a<0xf800)return q.shared_ram_[a-0xe000];if(a<0xfa00)return q.palette_ram_[a-0xf800];if(a>=0xfc00)return q.mcu_ram_[a-0xfc00];if(a>=0xfa00&&a<0xfa80){u16 c=a&~u16(0x007c);if(c==0xfa00){q.sound_to_main_pending_=false;return q.sound_to_main_latch_;}if(c==0xfa01)return static_cast<u8>(0xfc|(q.main_to_sound_pending_?2:0)|(q.sound_to_main_pending_?1:0));}return 0xff;}
u8 Bus::readSub(u16 a){Bus& q=b();if(a<0x8000)return q.sub_rom_[a];if(a>=0xe000&&a<0xf800)return q.shared_ram_[a-0xe000];return 0xff;}
void Bus::updateSoundNmi(){
 Bus& q=b();
 const bool level=q.sound_nmi_enabled_&&q.main_to_sound_pending_;
 if(level&&!q.sound_nmi_line_&&q.soundcpu_)q.soundcpu_->requestNmi();
 q.sound_nmi_line_=level;
}
u8 Bus::readSound(u16 a){Bus& q=b();if(a<0x8000)return q.sound_rom_[a];if(a<0x9000)return q.sound_ram_[a-0x8000];if(a>=0x9000&&a<0xa000)return (a&1)?(q.audio_?q.audio_->ym2203DataRead():0xff):(q.audio_?q.audio_->ym2203Status():0);if(a>=0xa000&&a<0xb000)return (a&1)?(q.audio_?q.audio_->ym3526DataRead():0xff):(q.audio_?q.audio_->ym3526Status():0);if(a>=0xb000&&a<0xc000){switch(a&3){case 0:q.main_to_sound_pending_=false;q.updateSoundNmi();return q.sound_latch_;case 1:return static_cast<u8>(0xfc|(q.main_to_sound_pending_?2:0)|(q.sound_to_main_pending_?1:0));default:return 0xff;}}if(a>=0xe000)return 0x00; /* MAME audiocpu ROM region is zero-filled; diagnostic ROM socket is unpopulated */ return 0xff;}
void Bus::writeMain(u16 a,u8 v){Bus& q=b();
 if(a>=0xc000&&a<0xdd00){q.video_ram_[a-0xc000]=v;if(q.video_)q.video_->markDirty();return;}
 if(a>=0xdd00&&a<0xe000){q.object_ram_[a-0xdd00]=v;if(q.video_)q.video_->markDirty();return;}
 if(a>=0xe000&&a<0xf800){q.shared_ram_[a-0xe000]=v;return;}
 if(a>=0xf800&&a<0xfa00){q.palette_ram_[a-0xf800]=v;if(q.video_)q.video_->markDirty();return;}
 if(a>=0xfc00){q.mcu_ram_[a-0xfc00]=v;return;}
 if(a>=0xfa00&&a<0xfa80){u16 c=a&~u16(0x007c);if(c==0xfa00){
     // The generic latch's data-pending output is level-sensitive. A second
     // write while the previous command is still unread does not create a new
     // low->high transition at the ALL_HIGH NMI merger, so it must not generate
     // a second Z80 NMI edge.
     q.sound_latch_=v;
     q.main_to_sound_pending_=true;
     q.updateSoundNmi();
     return;
   }if(c==0xfa03){
     const bool run=(v==0);
     if(!run && q.sound_released_){
       if(q.soundcpu_){q.soundcpu_->clearIrq();q.soundcpu_->reset();}
       if(q.audio_)q.audio_->chipReset();
       q.sound_to_main_pending_=false;
       q.sound_nmi_enabled_=false;
       q.updateSoundNmi();
     }
     q.sound_released_=run;
     return;
   }}
 if(a>=0xfa80&&a<0xfb00){q.watchdog_vblanks_=0;return;}
 if(a>=0xfb00&&a<0xfb40){if(q.sub_released_&&q.subcpu_)q.subcpu_->requestNmi();return;}
 if(a>=0xfb40&&a<0xfb80){bool oldSub=q.sub_released_;q.bank_control_=v;q.sub_released_=(v&0x10)!=0;q.mcu_enabled_=(v&0x20)!=0;q.video_enabled_=(v&0x40)!=0;q.flip_screen_=(v&0x80)!=0;if(oldSub&&!q.sub_released_&&q.subcpu_)q.subcpu_->reset();if(q.mcu_)q.mcu_->setReset(!q.mcu_enabled_);if(q.video_){q.video_->setEnabled(q.video_enabled_);q.video_->setFlipScreen(q.flip_screen_);}return;}
}
void Bus::writeSub(u16 a,u8 v){Bus& q=b();if(a>=0xe000&&a<0xf800)q.shared_ram_[a-0xe000]=v;}
void Bus::writeSound(u16 a,u8 v){Bus& q=b();if(a>=0x8000&&a<0x9000){q.sound_ram_[a-0x8000]=v;return;}if(a>=0x9000&&a<0xa000){if(q.audio_){if(a&1)q.audio_->ym2203Data(v);else q.audio_->ym2203Address(v);}return;}if(a>=0xa000&&a<0xb000){if(q.audio_){if(a&1)q.audio_->ym3526Data(v);else q.audio_->ym3526Address(v);}return;}if(a>=0xb000&&a<0xc000){switch(a&3){case 0:q.sound_to_main_latch_=v;q.sound_to_main_pending_=true;return;case 1:q.sound_nmi_enabled_=true;q.updateSoundNmi();return;case 2:q.sound_nmi_enabled_=false;q.updateSoundNmi();return;default:return;}}}

bool Bus::watchdogVblank(){
 Bus& q=b();
 if(q.watchdog_vblanks_<128u)++q.watchdog_vblanks_;
 return q.watchdog_vblanks_>=128u;
}
u8 Bus::mcuReadP1() const { const Bus& q=b(); return q.input_?q.input_->readIN0():0xff; }
u8 Bus::mcuReadP3() const { return b().mcu_port3_in_; }
void Bus::mcuWriteP1(u8 data){
 Bus& q=b();
 // P1.6 falling edge asserts the main Z80 IRQ; the vector is MCRAM[0].
 if((q.mcu_port1_out_&0x40) && !(data&0x40) && q.maincpu_)q.maincpu_->requestIrqHold(q.mcu_ram_[0]);
 q.mcu_port1_out_=data;
}
bool Bus::mcuWriteP2(u8 data){
 Bus& q=b();bool pulse=false;
 // P2.4 low->high clocks the board PAL. P2.0-3 are address bits 8-11;
 // P4 supplies bits 0-7. P1.7 selects read (1) or write (0).
 if(!(q.mcu_port2_out_&0x10) && (data&0x10)){
   const unsigned address=unsigned(q.mcu_port4_out_)|((unsigned(data)&0x0f)<<8);
   if(q.mcu_port1_out_&0x80){
     if((address&0x0800)==0){
       if(q.input_){switch(address&3){case 0:q.mcu_port3_in_=q.input_->readDSW1();break;case 1:q.mcu_port3_in_=q.input_->readDSW2();break;case 2:q.mcu_port3_in_=q.input_->readP1();break;default:q.mcu_port3_in_=q.input_->readP2();break;}}
     }else if((address&0x0c00)==0x0c00)q.mcu_port3_in_=q.mcu_ram_[address&0x03ff];
     pulse=true;
   }else if((address&0x0c00)==0x0c00)q.mcu_ram_[address&0x03ff]=q.mcu_port3_out_;
 }
 q.mcu_port2_out_=data;return pulse;
}
void Bus::mcuWriteP3(u8 data){b().mcu_port3_out_=data;}
void Bus::mcuWriteP4(u8 data){b().mcu_port4_out_=data;}

}
