// Created by Jacob Hodgkins
#include "Bus.h"
#include "../input/MillipedeInput.h"
#include "../video/MillipedeVideo.h"
#include "../audio/MillipedeAudio.h"
#include <algorithm>

namespace board_millipede {
Bus::Bus():input_(0),video_dev_(0),audio_(0),earom_addr_(0),earom_data_(0),earom_control_state_(0),irq_ack_(false),vblank_(false),wait_cycles_(0),watchdog_writes_(0),unmapped_reads_(0),unmapped_writes_(0){ram_.fill(0);video_.fill(0);rom_.fill(0xff);earom_.fill(0xff);out_.fill(false);}
void Bus::attach(MillipedeInput* i,MillipedeVideo* v,MillipedeAudio* a){input_=i;video_dev_=v;audio_=a;}
void Bus::reset(bool cold){
    if(cold){ram_.fill(0);video_.fill(0);out_.fill(false);watchdog_writes_=0;unmapped_reads_=0;unmapped_writes_=0;}
    else out_.fill(false);
    // The ER2055 is nonvolatile. A board reset deselects it but does not erase
    // its 64 bytes or needlessly clear its address/data latch.
    earom_control_state_=0;irq_ack_=false;if(cold)vblank_=false;wait_cycles_=0;
}
bool Bus::installProgram(const std::vector<u8>& r){if(r.size()!=rom_.size())return false;std::copy(r.begin(),r.end(),rom_.begin());return true;}

u8 Bus::read(u16 address){
    const u16 a=address&0x7fff;
    // Instruction fetches dominate the 6502 bus traffic. Put the fixed ROM
    // window first so the common hot path takes a single range check instead
    // of walking every I/O range on each opcode/operand byte.
    if(a>=0x4000)return rom_[a-0x4000];
    if(a<=0x03ff)return ram_[a];
    if(a>=0x0400&&a<=0x040f){
        if(!audio_)return 0xff;
        const u8 reg=static_cast<u8>(a&0x0f);
        if(reg==8&&input_)audio_->pokey(0).setAllPot(input_->dsw1());
        return audio_->pokey(0).read(reg);
    }
    if(a>=0x0800&&a<=0x080f){
        if(!audio_)return 0xff;
        const u8 reg=static_cast<u8>(a&0x0f);
        if(reg==8&&input_)audio_->pokey(1).setAllPot(input_->dsw2());
        return audio_->pokey(1).read(reg);
    }
    if(a>=0x1000&&a<=0x13ff){++wait_cycles_;return video_[a-0x1000];}
    if(a==0x2000)return input_?input_->readIN0(vblank_,dswSelect(),flipScreen()):0xff;
    if(a==0x2001)return input_?input_->readIN1(dswSelect(),flipScreen()):0xff;
    if(a==0x2010)return input_?input_->readIN2(controlSelect()):0xff;
    if(a==0x2011)return input_?input_->readIN3():0xff;
    if(a==0x2030)return earom_data_;
    ++unmapped_reads_;
    return 0xff;
}

void Bus::earomUpdateState(){
    if(!earomSelected())return;
    switch(earom_control_state_&(EaromC1|EaromC2)){
        case 0: // write mode; real device can only clear bits without erase first
            earom_[earom_addr_&0x3f]&=earom_data_;
            break;
        case EaromC2: // erase mode
            earom_[earom_addr_&0x3f]=0xff;
            break;
        default: // read and unused modes do not alter the array
            break;
    }
}

void Bus::earomControl(u8 data){
    // Atari wiring: CK=DB0, C1=/DB1, C2=DB2, CS1=DB3, /CS2 tied low.
    // This follows the ER2055 state transitions used by MAME's standalone
    // device: control/select changes can act immediately; falling CK latches
    // read data and then performs the selected write/erase operation.
    const u8 oldControl=earom_control_state_;
    u8 next=static_cast<u8>(oldControl&EaromCK);
    if((data&0x02)==0)next|=EaromC1;
    if(data&0x04)next|=EaromC2;
    if(data&0x08)next|=EaromCS1;
    next|=EaromCS2;
    earom_control_state_=next;
    if(earomSelected()&&earom_control_state_!=oldControl)earomUpdateState();

    const u8 beforeClock=earom_control_state_;
    if(data&0x01)earom_control_state_|=EaromCK;else earom_control_state_&=static_cast<u8>(~EaromCK);
    const bool changed=(earom_control_state_!=beforeClock);
    if(earomSelected()&&changed&&(earom_control_state_&EaromCK)==0){
        if(earom_control_state_&EaromC1)earom_data_=earom_[earom_addr_&0x3f];
        earomUpdateState();
    }
}

void Bus::write(u16 address,u8 data){
    const u16 a=address&0x7fff;
    if(a<=0x03ff){ram_[a]=data;return;}
    if(a>=0x0400&&a<=0x040f){if(audio_)audio_->pokey(0).write(static_cast<u8>(a&0xf),data);return;}
    if(a>=0x0800&&a<=0x080f){if(audio_)audio_->pokey(1).write(static_cast<u8>(a&0xf),data);return;}
    if(a>=0x1000&&a<=0x13ff){++wait_cycles_;video_[a-0x1000]=data;return;}
    if(a>=0x2480&&a<=0x249f){if(video_dev_)video_dev_->writePalette(static_cast<u8>(a-0x2480),data);return;}
    if(a>=0x2500&&a<=0x2507){out_[a&7]=(data&0x80)!=0;return;}
    if(a==0x2600){irq_ack_=true;return;}
    if(a==0x2680){++watchdog_writes_;return;}
    if(a==0x2700){earomControl(data);return;}
    if(a>=0x2780&&a<=0x27bf){earom_addr_=static_cast<u8>(a&0x3f);earom_data_=data;return;}
    ++unmapped_writes_;
}
bool Bus::consumeIrqAck(){const bool b=irq_ack_;irq_ack_=false;return b;}
}
