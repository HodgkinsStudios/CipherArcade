#include "Bus.h"
#include "Timing.h"
#include "../cpu/Z80.h"
#include "../video/PolePositionVideo.h"
#include "../audio/PolePositionAudio.h"
#include "../input/PolePositionInput.h"
#include "../custom/Namco51xx.h"
#include "../custom/Namco52xx.h"
#include "../custom/Namco53xx.h"
#include "../custom/Namco54xx.h"
#include <algorithm>

namespace board_polepositionii {

PolePositionSubBus::PolePositionSubBus() : board_(0), which_(0) {}
void PolePositionSubBus::attach(PolePositionBus* b,int w){board_=b;which_=w&1;}
u8 PolePositionSubBus::read8(u16 a){return board_?board_->subRead8(which_,a):0xff;}
void PolePositionSubBus::write8(u16 a,u8 v){if(board_)board_->subWrite8(which_,a,v);}
u16 PolePositionSubBus::read16(u16 a){return board_?board_->subRead16(which_,a):0xffff;}
void PolePositionSubBus::write16(u16 a,u16 v){if(board_)board_->subWrite16(which_,a,v);}

PolePositionBus::PolePositionBus()
 : video_(0),audio_(0),input_(0),z80_(0),namco51_(0),namco52_(0),namco53_(0),namco54_(0),mainrom_(0),scanline_(0),adc_value_(0),adc_done_(true),
   io06_control_(0),io51_mode_(0),io51_read_phase_(0),io51_coin_args_(0),credits_(0),last_in0_(0xff),last_buttons_(0),io53_phase_(0),
   pp2_last_result_(0),pp2_last_signed_(0),pp2_last_unsigned_(0) {
    subrom_[0]=subrom_[1]=0; subbus_[0].attach(this,0);subbus_[1].attach(this,1);nvram_.fill(0xff);reset();
}
void PolePositionBus::connect(PolePositionVideo* v,PolePositionAudio* a,PolePositionInput* i,Z80* z){video_=v;audio_=a;input_=i;z80_=z;}
void PolePositionBus::connectCustom(Namco51xx* n51,Namco52xx* n52,Namco53xx* n53,Namco54xx* n54){namco51_=n51;namco52_=n52;namco53_=n53;namco54_=n54;}
void PolePositionBus::installROM(const std::array<u8,0x3000>* m,const std::array<u8,0x8000>* s1,const std::array<u8,0x8000>* s2){mainrom_=m;subrom_[0]=s1;subrom_[1]=s2;}
void PolePositionBus::reset(){
    soundram_.fill(0);sprite_.fill(0);road_.fill(0);alpha_.fill(0);view_.fill(0);latch_.fill(false);
    sub_nvi_enable_[0]=sub_nvi_enable_[1]=false;sub_nvi_clear_pending_[0]=sub_nvi_clear_pending_[1]=false;scanline_=0;adc_value_=0;adc_done_=false;adc_busy_cycles_=0;watchdog_vblanks_=0;custom_io_reset_=true;io06_control_=0;io06_data_writes_.fill(0);io06_data_reads_.fill(0);io06_control_writes_=0;
    io51_mode_=0;io51_read_phase_=0;io51_coin_args_=0;credits_=0;coins_[0]=coins_[1]=0;
    coins_per_credit_[0]=coins_per_credit_[1]=1;credits_per_coin_[0]=credits_per_coin_[1]=1;last_in0_=0xff;last_buttons_=0;io53_phase_=0;
    pp2_last_result_=0;pp2_last_signed_=0;pp2_last_unsigned_=0;

    // Machine reset drives LS259 Q1 low, which holds all four Namco custom
    // devices in reset until the Z80 explicitly releases them.  Do this here
    // as well so the firmware MCUs cannot execute ahead of the board reset
    // sequence after a host-side reset.
    if (namco51_) namco51_->resetLine(false);
    if (namco52_) namco52_->resetLine(false);
    if (namco53_) namco53_->resetLine(false);
    if (namco54_) namco54_->resetLine(false);
    if (audio_) audio_->resetCustomIO();
}

void PolePositionBus::resetCustomIOState(){
    io51_mode_=0;io51_read_phase_=0;io51_coin_args_=0;credits_=0;coins_[0]=coins_[1]=0;
    coins_per_credit_[0]=coins_per_credit_[1]=1;credits_per_coin_[0]=credits_per_coin_[1]=1;
    last_in0_=0xff;last_buttons_=0;io53_phase_=0;
    if (namco51_) namco51_->resetLine(false);
    if (namco52_) namco52_->resetLine(false);
    if (namco53_) namco53_->resetLine(false);
    if (namco54_) namco54_->resetLine(false);
    if(audio_)audio_->resetCustomIO();
}
void PolePositionBus::mergeByte(u16& w,u16 a,u8 v){if((a&1)==0)w=static_cast<u16>((w&0x00ff)|(u16(v)<<8));else w=static_cast<u16>((w&0xff00)|v);}

u8 PolePositionBus::readyRead() const {u8 r=0xff;if(scanline_>=128)r^=0x02;if(adc_done_)r^=0x08;return r;}

u8 PolePositionBus::read8(u16 a){
    if(a<0x3000)return mainrom_?(*mainrom_)[a]:0xff;
    if(a>=0x3000&&a<0x4000)return nvram_[(a-0x3000)&0x7ff];
    if(a>=0x4000&&a<0x4800)return static_cast<u8>(sprite_[a-0x4000]);
    if(a>=0x4800&&a<0x4c00)return static_cast<u8>(road_[a-0x4800]);
    if(a>=0x4c00&&a<0x5000)return static_cast<u8>(alpha_[a-0x4c00]);
    if(a>=0x5000&&a<0x5800)return static_cast<u8>(view_[a-0x5000]);
    if((a&0xf000)==0x8000){unsigned o=a&0x3ff;if(o>=0x3c0&&audio_)return audio_->readSound(static_cast<u8>(o-0x3c0));return soundram_[o];}
    if((a&0xf100)==0x9000)return io06Read();
    if((a&0xf100)==0x9100)return io06_control_;
    if((a&0xf300)==0xa000)return readyRead();
    return 0xff;
}
void PolePositionBus::write8(u16 a,u8 v){
    if(a>=0x3000&&a<0x4000){nvram_[(a-0x3000)&0x7ff]=v;return;}
    if(a>=0x4000&&a<0x4800){sprite_[a-0x4000]=(sprite_[a-0x4000]&0xff00)|v;return;}
    if(a>=0x4800&&a<0x4c00){road_[a-0x4800]=(road_[a-0x4800]&0xff00)|v;return;}
    if(a>=0x4c00&&a<0x5000){alpha_[a-0x4c00]=(alpha_[a-0x4c00]&0xff00)|v;return;}
    if(a>=0x5000&&a<0x5800){view_[a-0x5000]=(view_[a-0x5000]&0xff00)|v;return;}
    if((a&0xf000)==0x8000){unsigned o=a&0x3ff;if(o>=0x3c0&&audio_)audio_->writeSound(static_cast<u8>(o-0x3c0),v);else soundram_[o]=v;return;}
    if((a&0xf100)==0x9000){io06Write(v);return;}
    if((a&0xf100)==0x9100){control06Write(v);return;}
    if((a&0xf300)==0xa000){latchWrite(a&7,(v&1)!=0);return;}
    if((a&0xf300)==0xa100){watchdog_vblanks_=0;return;}
    if((a&0xf300)==0xa200){if(audio_)audio_->writeEngineLSB(v);return;}
    if((a&0xf300)==0xa300){if(audio_)audio_->writeEngineMSB(v);return;}
}
u8 PolePositionBus::ioRead(u16 port){
    if((port&0xff)!=0)return 0xff;
    // Reading the ADC clears its active-low INTR latch.
    adc_done_=false;
    return adc_value_;
}
void PolePositionBus::ioWrite(u16 port,u8){
    if((port&0xff)!=0)return;
    // ADC0804 conversion takes 74 ADC clocks.  Pole Position clocks it at
    // 384 kHz, exactly one eighth of the 3.072 MHz Z80 clock: 592 CPU cycles.
    if(adc_busy_cycles_<=0){adc_done_=false;adc_busy_cycles_=static_cast<int>(PolePositionTiming::CpuCyclesPerAdcConversion);}
}
void PolePositionBus::tick(int cpuCycles){
    if(adc_busy_cycles_<=0||cpuCycles<=0)return;
    adc_busy_cycles_-=cpuCycles;
    if(adc_busy_cycles_<=0){
        adc_busy_cycles_=0;
        adc_value_=input_?(latch_[3]?input_->accelerator():input_->brake()):0;
        adc_done_=true;
    }
}
bool PolePositionBus::watchdogVblank(){
    // The board watchdog is configured for 16 vertical-blank periods.
    // Any write through the A100 decoder resets this count.
    return ++watchdog_vblanks_ >= 16;
}
void PolePositionBus::latchWrite(int i,bool v){
    latch_[i&7]=v;
    if(i==0&&z80_)z80_->clearIrq();
    else if(i==1){
        // LS259 Q1 is the active-low reset shared by the four Namco custom
        // devices (51XX/52XX/53XX/54XX).  The 06XX itself is not reset here.
        custom_io_reset_=!v;
        if(custom_io_reset_)resetCustomIOState();
        else { if(namco51_)namco51_->resetLine(true); if(namco52_)namco52_->resetLine(true); if(namco53_)namco53_->resetLine(true); if(namco54_)namco54_->resetLine(true); }
    }
    else if(i==2&&audio_)audio_->setEnabled(v);
    else if(i==7&&video_)video_->setChacl(v);
}

void PolePositionBus::subNviEnableWrite(int which,bool value){
    const int w=which&1;
    sub_nvi_enable_[w]=value;
    if(!value)sub_nvi_clear_pending_[w]=true;
}
void PolePositionBus::control06Write(u8 v){
    ++io06_control_writes_;
    io06_control_=v;
}
void PolePositionBus::io06ClockEdge(bool falling){
    if(!falling){
        if(namco51_) namco51_->chipSelect(false);
        if(namco52_) namco52_->chipSelect(false);
        if(namco53_) namco53_->chipSelect(false);
        if(namco54_) namco54_->chipSelect(false);
        return;
    }
    if(namco51_)namco51_->rw((io06_control_&0x10)!=0);
    if(namco51_)namco51_->chipSelect(!custom_io_reset_ && (io06_control_&0x01));
    if(namco53_)namco53_->chipSelect(!custom_io_reset_ && (io06_control_&0x02));
    if(namco52_)namco52_->chipSelect(!custom_io_reset_ && (io06_control_&0x04));
    if(namco54_)namco54_->chipSelect(!custom_io_reset_ && (io06_control_&0x08));
}

void PolePositionBus::write51(u8 d){
    d&=7;
    if(io51_coin_args_){int slot=4-io51_coin_args_;if(slot==0)coins_per_credit_[0]=std::max(1,int(d));else if(slot==1)credits_per_coin_[0]=std::max(1,int(d));else if(slot==2)coins_per_credit_[1]=std::max(1,int(d));else credits_per_coin_[1]=std::max(1,int(d));--io51_coin_args_;return;}
    switch(d){case 1:io51_coin_args_=4;credits_=0;break;case 2:io51_mode_=1;io51_read_phase_=0;break;case 5:io51_mode_=0;io51_read_phase_=0;break;default:break;}
}
u8 PolePositionBus::read51(){
    const u8 in0=input_?input_->in0(autoStart()):0xff;
    const u8 dswb=input_?input_->dswb():0xff;

    if(io51_mode_==0){
        switch((io51_read_phase_++)%3){
            case 0:return in0;
            case 1:return dswb;
            default:return 0;
        }
    }

    switch((io51_read_phase_++)%3){
        case 0:{
            const int in=~int(in0)&0xff;
            const int toggled=in^(~int(last_in0_)&0xff);
            last_in0_=in0;
            if(coins_per_credit_[0]>0){
                if((toggled&in&0x10)!=0){if(++coins_[0]>=coins_per_credit_[0]){credits_+=credits_per_coin_[0];coins_[0]-=coins_per_credit_[0];}}
                if((toggled&in&0x20)!=0){if(++coins_[1]>=coins_per_credit_[1]){credits_+=credits_per_coin_[1];coins_[1]-=coins_per_credit_[1];}}
                if((toggled&in&0x40)!=0)++credits_;
            }else credits_=100;

            if(io51_mode_==1){
                if((toggled&in&0x04)!=0 && credits_>=1){--credits_;io51_mode_=2;}
                else if((toggled&in&0x08)!=0 && credits_>=2){credits_-=2;io51_mode_=2;}
            }
            if((in&0x80)!=0)return 0xbb;
            credits_=std::max(0,std::min(99,credits_));
            return static_cast<u8>((credits_/10)*16+(credits_%10));
        }
        case 1:{
            int joy=dswb&0x0f;
            const int in=~int(in0)&0xff;
            const int toggled=in^last_buttons_;
            last_buttons_=(last_buttons_&2)|(in&1);
            joy|=(((toggled&in&0x01)^1)<<4);
            joy|=(((in&0x01)^1)<<5);
            return static_cast<u8>(joy);
        }
        default:{
            int joy=(dswb>>4)&0x0f;
            const int in=~int(in0)&0xff;
            const int toggled=in^last_buttons_;
            last_buttons_=(last_buttons_&1)|(in&2);
            joy|=(((toggled&in&0x02)^2)<<3);
            joy|=(((in&0x02)^2)<<4);
            return static_cast<u8>(joy);
        }
    }
}

u8 PolePositionBus::read53(){
    // Original 53XX Pole Position HLE protocol: one 8-read sequence. Read 0
    // returns steering, read 4 returns the two DSWA nibbles; the other reads
    // float high. This matches the pre-MCU MAME implementation and the data
    // organization produced by the real 53XX firmware.
    const int phase=(io53_phase_++)&7;
    if(phase==0)return input_?input_->steering():0x80;
    if(phase==4)return input_?input_->dswa():0xff;
    return 0xff;
}

u8 PolePositionBus::io06Read(){
    if(custom_io_reset_)return 0xff;
    if(!(io06_control_&0x10))return 0;
    u8 r=0xff;
    if(io06_control_&1){++io06_data_reads_[0];r&=(namco51_?namco51_->read():read51());}
    if(io06_control_&2){++io06_data_reads_[1];r&=(namco53_?namco53_->read():read53());}
    if(io06_control_&4)++io06_data_reads_[2];
    if(io06_control_&8)++io06_data_reads_[3];
    return r;
}
void PolePositionBus::io06Write(u8 v){
    if(custom_io_reset_)return;
    if(io06_control_&0x10)return;
    if(io06_control_&1){++io06_data_writes_[0];if(namco51_)namco51_->write(v);else write51(v);}
    if(io06_control_&2)++io06_data_writes_[1]; // 53XX is read-only on Pole Position
    if(io06_control_&4){
        ++io06_data_writes_[2];soundram_[0x3b0]=v;
        if(audio_)audio_->write52(v);
        if(namco52_)namco52_->write(v);
    }
    if(io06_control_&8){++io06_data_writes_[3];soundram_[0x3b1]=v;if(namco54_)namco54_->write(v);else if(audio_)audio_->write54(v);}
}

u16 PolePositionBus::polePositionIIProtectionRead(u16 address) const {
    // Namco PP2 IC25. The Z8002 handler is word-addressed; the 0x2000-byte
    // aperture repeats a 0x200-word state machine. Reads from offsets 000-0ff
    // latch a signed operand and return the previous product low byte. Reads
    // from 100-1ff latch an unsigned operand, return the previous product high
    // byte, then calculate the next signed*unsigned product. The real device
    // drives the same 8-bit result onto both byte lanes.
    const unsigned offset = (static_cast<unsigned>((address & ~1u) - 0x4000u) >> 1) & 0x1ffu;
    int result;
    if (offset < 0x100u) {
        pp2_last_signed_ = static_cast<u8>(offset);
        result = pp2_last_result_ & 0xff;
    } else {
        pp2_last_unsigned_ = static_cast<u8>(offset);
        result = (pp2_last_result_ >> 8) & 0xff;
        pp2_last_result_ = static_cast<int>(static_cast<signed char>(pp2_last_signed_)) *
                           static_cast<int>(pp2_last_unsigned_);
    }
    const u8 value = static_cast<u8>(result);
    return static_cast<u16>((static_cast<u16>(value) << 8) | value);
}

u8 PolePositionBus::subRead8(int w,u16 a) const {
    if(w==0 && a>=0x4000 && a<0x6000) {
        const u16 v=polePositionIIProtectionRead(a);
        return (a&1)?static_cast<u8>(v):static_cast<u8>(v>>8);
    }
    if(a<0x8000)return subrom_[w]?(*subrom_[w])[a]:0xff;
    if(a>=0x8000&&a<0x9000){u16 x=sprite_[(a-0x8000)>>1];return (a&1)?u8(x):u8(x>>8);}
    if(a>=0x9000&&a<0x9800){u16 x=road_[(a-0x9000)>>1];return (a&1)?u8(x):u8(x>>8);}
    if(a>=0x9800&&a<0xa000){u16 x=alpha_[(a-0x9800)>>1];return (a&1)?u8(x):u8(x>>8);}
    if(a>=0xa000&&a<0xb000){u16 x=view_[(a-0xa000)>>1];return (a&1)?u8(x):u8(x>>8);}
    return 0xff;
}
u16 PolePositionBus::subRead16(int w,u16 a) const {a&=~1u;if(w==0 && a>=0x4000 && a<0x6000)return polePositionIIProtectionRead(a);if(a<0x8000){return static_cast<u16>((u16(subRead8(w,a))<<8)|subRead8(w,a+1));}if(a>=0x8000&&a<0x9000)return sprite_[(a-0x8000)>>1];if(a<0x9800)return road_[(a-0x9000)>>1];if(a<0xa000)return alpha_[(a-0x9800)>>1];if(a<0xb000)return view_[(a-0xa000)>>1];return 0xffff;}
void PolePositionBus::subWrite8(int w,u16 a,u8 v){
    if(a>=0x6000&&a<0x8000){subNviEnableWrite(w,(v&1)!=0);return;}
    // The Z8002 map is 16-bit but byte stores are legal. Preserve the other
    // lane exactly as COMBINE_DATA does for the mirrored scroll registers.
    if((a&0xc700)==0xc000){u16 value=video_?video_->scroll():0;mergeByte(value,a,v);if(video_)video_->setScroll(value);return;}
    if((a&0xc700)==0xc100){u16 value=video_?video_->roadVScroll():0;mergeByte(value,a,v);if(video_)video_->setRoadVScroll(value);return;}
    if(a>=0x8000&&a<0x9000){mergeByte(sprite_[(a-0x8000)>>1],a,v);return;}
    if(a>=0x9000&&a<0x9800){mergeByte(road_[(a-0x9000)>>1],a,v);return;}
    if(a>=0x9800&&a<0xa000){mergeByte(alpha_[(a-0x9800)>>1],a,v);return;}
    if(a>=0xa000&&a<0xb000){mergeByte(view_[(a-0xa000)>>1],a,v);return;}
}
void PolePositionBus::subWrite16(int w,u16 a,u16 v){
    a&=~1u;
    if(a>=0x6000&&a<0x8000){subNviEnableWrite(w,(v&1)!=0);return;}
    if(a>=0x8000&&a<0x9000){sprite_[(a-0x8000)>>1]=v;return;}
    if(a>=0x9000&&a<0x9800){road_[(a-0x9000)>>1]=v;return;}
    if(a>=0x9800&&a<0xa000){alpha_[(a-0x9800)>>1]=v;return;}
    if(a>=0xa000&&a<0xb000){view_[(a-0xa000)>>1]=v;return;}
    if((a&0xc701)==0xc000){if(video_)video_->setScroll(v);return;}
    if((a&0xc701)==0xc100){if(video_)video_->setRoadVScroll(v);return;}
}
}
