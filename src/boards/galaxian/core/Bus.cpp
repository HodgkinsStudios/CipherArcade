// Created by Jacob Hodgkins.
#include "Bus.h"
#include "../input/GalaxianInput.h"
#include "../audio/GalaxianAudio.h"
#include "../video/GalaxianVideo.h"
#include <algorithm>

namespace board_galaxian {
Bus::Bus():input_(0),audio_(0),video_(0),irq_enabled_(false),raster_y_(0),raster_master_x_(0),watchdog_reads_(0),
           coin_locked_(false),coin_counter_line_(false),coin_counter_(0){
    rom_.fill(0xff); start_lamps_.fill(false); reset(true);
}

void Bus::connectDevices(GalaxianInput* i,GalaxianAudio* a,GalaxianVideo* v){input_=i;audio_=a;video_=v;}

void Bus::reset(bool clearRam){
    if(clearRam){ram_.fill(0);video_ram_.fill(0);object_ram_.fill(0);coin_counter_=0;}
    irq_enabled_=false; raster_y_=raster_master_x_=0; watchdog_reads_=0;
    start_lamps_.fill(false); coin_locked_=false; coin_counter_line_=false;
    if(video_){video_->setFlipX(false);video_->setFlipY(false);video_->setStarsEnabled(false,0,0);}
}

void Bus::installProgramROM(const std::vector<u8>& r){
    rom_.fill(0xff);
    std::copy(r.begin(),r.begin()+std::min(r.size(),rom_.size()),rom_.begin());
}

void Bus::flushCurrentVideoScanline(){
    if(video_) video_->renderScanlineOnce(raster_y_,video_ram_,object_ram_);
}

u8 Bus::read8(u16 a){
    if(a<0x4000) return rom_[a];
    if(a>=0x4000&&a<=0x47ff) return ram_[a&0x3ff];
    if(a>=0x5000&&a<=0x57ff) return video_ram_[a&0x3ff];
    if(a>=0x5800&&a<=0x5fff) return object_ram_[a&0xff];
    if(a>=0x6000&&a<=0x67ff) return input_?input_->readIN0():0;
    if(a>=0x6800&&a<=0x6fff) return input_?input_->readIN1():0;
    if(a>=0x7000&&a<=0x77ff) return input_?input_->readIN2():0;
    if(a>=0x7800&&a<=0x7fff){++watchdog_reads_;return 0xff;}
    // Galaxian explicitly leaves the rest of the Z80 space unmapped high.
    return 0xff;
}

void Bus::write8(u16 a,u8 v){
    if(a>=0x4000&&a<=0x47ff){ram_[a&0x3ff]=v;return;}
    if(a>=0x5000&&a<=0x57ff){flushCurrentVideoScanline();video_ram_[a&0x3ff]=v;return;}
    if(a>=0x5800&&a<=0x5fff){flushCurrentVideoScanline();object_ram_[a&0xff]=v;return;}

    if(a>=0x6000&&a<=0x67ff){
        const int latch=a&7;
        switch(latch){
            case 0: start_lamps_[0]=(v&1)!=0; break;
            case 1: start_lamps_[1]=(v&1)!=0; break;
            case 2: coin_locked_=(v&1)==0; break; // lockout is active low
            case 3: {
                const bool line=(v&1)!=0;
                if(line&&!coin_counter_line_) ++coin_counter_;
                coin_counter_line_=line;
                break;
            }
            default:
                if(audio_) audio_->writeLfoBit(latch-4,v);
                break;
        }
        return;
    }

    if(a>=0x6800&&a<=0x6fff){if(audio_)audio_->writeSoundBit(a&7,v);return;}

    if(a>=0x7000&&a<=0x77ff){
        switch(a&7){
            case 1: irq_enabled_=(v&1)!=0; break;
            case 4: flushCurrentVideoScanline(); if(video_)video_->setStarsEnabled((v&1)!=0,raster_y_,raster_master_x_); break;
            case 6: flushCurrentVideoScanline(); if(video_)video_->setFlipX((v&1)!=0); break;
            case 7: flushCurrentVideoScanline(); if(video_)video_->setFlipY((v&1)!=0); break;
            default: break;
        }
        return;
    }

    if(a>=0x7800&&a<=0x7fff){if(audio_)audio_->writePitch(v);return;}
    // Unmapped writes above 0x7fff are intentionally ignored.
}
} // namespace board_galaxian
