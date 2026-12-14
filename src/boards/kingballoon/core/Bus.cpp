#include "Bus.h"
#include "../video/KingBallVideo.h"
#include "../audio/KingBallAudio.h"
#include "../audio/KingBallSoundBus.h"
#include "../input/KingBallInput.h"
#include "../cpu/Z80.h"
#include <algorithm>
namespace board_kingballoon {
Bus::Bus():video_(0),audio_(0),input_(0),sound_(0),cpu_(0){rom_.fill(0xff);powerOnReset();}
void Bus::connect(KingBallVideo*v,KingBallAudio*a,KingBallInput*i,KingBallSoundBus*s,Z80*c){video_=v;audio_=a;input_=i;sound_=s;cpu_=c;}
bool Bus::installProgramROM(const std::vector<u8>&r){if(r.size()!=rom_.size())return false;std::copy(r.begin(),r.end(),rom_.begin());return true;}
void Bus::powerOnReset(){ram_.fill(0);vram_.fill(0);objram_.fill(0);watchdog_reads_=coin_counter_pulses_=0;coin_counter_line_=false;reset();}
void Bus::reset(){irq_enable_=false;coin_counter_line_=false;speech_mux_=0;speech_cmd_=0;if(cpu_)cpu_->clearIrq();if(video_){video_->setFlipX(false);video_->setFlipY(false);}if(sound_)sound_->setLatch(0xff);}
u8 Bus::mappedRead(u16 a) const{
    if(a<0x4000)return rom_[a];
    if(a>=0x8000&&a<=0x87ff)return ram_[a&0x3ff];
    if(a>=0x9000&&a<=0x97ff)return vram_[a&0x3ff];
    if(a>=0x9800&&a<=0x9fff)return objram_[a&0xff];
    if(input_){if(a>=0xa000&&a<=0xa7ff)return input_->readIN0(speech_mux_);if(a>=0xa800&&a<=0xafff)return input_->readIN1(audio_?audio_->noiseBit():false);if(a>=0xb000&&a<=0xb7ff)return input_->readIN2();}
    return 0xff;
}
u8 Bus::read8(u16 a){if(a>=0xb800&&a<=0xbfff){++watchdog_reads_;return 0xff;}return mappedRead(a);}
void Bus::write8(u16 a,u8 v){
    if(a>=0x8000&&a<=0x87ff){ram_[a&0x3ff]=v;return;}
    if(a>=0x9000&&a<=0x97ff){vram_[a&0x3ff]=v;return;}
    if(a>=0x9800&&a<=0x9fff){objram_[a&0xff]=v;return;}
    if(a>=0xa000&&a<=0xa7ff){
        const unsigned off=a&7;
        if(off==3){
            const bool line=(v&1)!=0;
            if(line&&!coin_counter_line_)++coin_counter_pulses_;
            coin_counter_line_=line;
        }else if(off>=4&&audio_)audio_->writeLfo(off-4,v);
        // A000-A002 are Moon Cresta graphics-bank latches, but King & Balloon
        // uses init_galaxian, whose tile/sprite extension callbacks ignore them.
        return;
    }
    if(a>=0xa800&&a<=0xafff){if(audio_)audio_->writeSound(a&7,v);return;}
    if(a>=0xb000&&a<=0xb7ff){
        switch(a&7){
            case 0: speech_cmd_=u8((speech_cmd_&2)|(v&1)); break;
            case 1: irq_enable_=(v&1)!=0;if(!irq_enable_&&cpu_)cpu_->clearIrq();break;
            case 2: speech_cmd_=u8((speech_cmd_&1)|((v&1)<<1));if(sound_)sound_->setLatch(u8(0xf0|speech_cmd_));break;
            case 3: speech_mux_=v;break;
            case 4: break; // stars are physically disabled for King & Balloon
            case 6: if(video_)video_->setFlipX((v&1)!=0);break;
            case 7: if(video_)video_->setFlipY((v&1)!=0);break;
        }return;
    }
    if(a>=0xb800&&a<=0xbfff&&audio_)audio_->writePitch(v);
}
u8 Bus::ioRead(u16){return 0xff;} void Bus::ioWrite(u16,u8){}
}
