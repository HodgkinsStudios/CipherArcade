#include "Emulator.h"
#include "../rom/EmbeddedBurgerTimeROM.h"
#include <algorithm>
#include <cstring>
#include <sstream>
namespace board_burgertime {
Emulator::Emulator():main_bus_(*this),audio_bus_(*this),main_cpu_(main_bus_),audio_cpu_(audio_bus_){}
static u8 cpu7Bitswap(u8 x){return u8((((x>>6)&1)<<7)|(((x>>5)&1)<<6)|(((x>>3)&1)<<5)|(((x>>4)&1)<<4)|(((x>>2)&1)<<3)|(((x>>7)&1)<<2)|(x&0x03));}
u8 Emulator::MainBus::read(u16 a) {
    if (a <= 0x07ff) return e_.ram_[a];
    if (a >= 0x0c00 && a <= 0x0c0f) return e_.palette_ram_[a & 15];
    if (a >= 0x1000 && a <= 0x13ff) return e_.video_ram_[a - 0x1000];
    if (a >= 0x1400 && a <= 0x17ff) return e_.color_ram_[a - 0x1400];
    if (a >= 0x1800 && a <= 0x1bff) {
        const int o = a - 0x1800, x = o / 32, y = o % 32;
        return e_.video_ram_[32 * y + x];
    }
    if (a >= 0x1c00 && a <= 0x1fff) {
        const int o = a - 0x1c00, x = o / 32, y = o % 32;
        return e_.color_ram_[32 * y + x];
    }
    if (a == 0x4000) return e_.input_.p1();
    if (a == 0x4001) return e_.input_.p2();
    if (a == 0x4002) return e_.input_.system();
    if (a == 0x4003) return e_.input_.dsw1(e_.vblank());
    if (a == 0x4004) return e_.input_.dsw2();
    if (a >= 0xb000) return e_.main_rom_[a - 0xb000];
    return 0xff;
}
u8 Emulator::MainBus::readOpcode(u16 a){u8 v=read(a);if(had_written_){had_written_=false;if((a&0x0104)==0x0104)v=cpu7Bitswap(v);}return v;}
void Emulator::MainBus::write(u16 a,u8 v){
    had_written_=true;
    if(a<=0x07ff){e_.ram_[a]=v;return;}if(a>=0x0c00&&a<=0x0c0f){e_.palette_ram_[a&15]=v;return;}
    if(a>=0x1000&&a<=0x13ff){e_.video_ram_[a-0x1000]=v;return;}if(a>=0x1400&&a<=0x17ff){e_.color_ram_[a-0x1400]=v;return;}
    if(a>=0x1800&&a<=0x1bff){int o=a-0x1800,x=o/32,y=o%32;e_.video_ram_[32*y+x]=v;return;}
    if(a>=0x1c00&&a<=0x1fff){int o=a-0x1c00,x=o/32,y=o%32;e_.color_ram_[32*y+x]=v;return;}
    if(a==0x4002){e_.flip_=(v&1)!=0;return;}if(a==0x4003){e_.sound_latch_=v;e_.sound_pending_=true;return;}if(a==0x4004){e_.scroll0_=v;return;}
}
u8 Emulator::AudioBus::read(u16 a){if(a<=0x1fff)return e_.audio_ram_[a&0x3ff];if(a>=0xa000&&a<=0xbfff){e_.sound_pending_=false;return e_.sound_latch_;}if(a>=0xe000)return e_.audio_rom_[(a-0xe000)&0xfff];return 0xff;}
void Emulator::AudioBus::write(u16 a,u8 v){if(a<=0x1fff){e_.audio_ram_[a&0x3ff]=v;return;}if(a>=0x2000&&a<=0x3fff){e_.audio_.ay1().writeData(v);return;}if(a>=0x4000&&a<=0x5fff){e_.audio_.ay1().writeAddress(v);return;}if(a>=0x6000&&a<=0x7fff){e_.audio_.ay2().writeData(v);return;}if(a>=0x8000&&a<=0x9fff){e_.audio_.ay2().writeAddress(v);return;}if(a>=0xc000&&a<=0xdfff){e_.setAudioNmiEnable((v&1)!=0);return;}}
bool Emulator::vblank()const{const int scan=int((machine_cycles_/BurgerTimeTiming::MainCyclesPerScanline)%BurgerTimeTiming::VTotal);return scan<8||scan>=248;}
void Emulator::updateAudioNmiCombined(){const bool n=audio_nmi_enable_&&audio_timer_high_;if(n&&!audio_nmi_combined_)audio_cpu_.pulseNMI();audio_nmi_combined_=n;}
void Emulator::setAudioNmiEnable(bool e){audio_nmi_enable_=e;updateAudioNmiCombined();}
void Emulator::updateAudioTimerForCycle(u64 c){const int scan=int((c/BurgerTimeTiming::MainCyclesPerScanline)%BurgerTimeTiming::VTotal);audio_timer_high_=(scan&8)!=0;updateAudioNmiCombined();}
void Emulator::updateCoins(){const auto&s=input_.state();if(s.coin1&&!prev_coin1_)main_cpu_.pulseIRQ();if(s.coin2&&!prev_coin2_)main_cpu_.pulseIRQ();prev_coin1_=s.coin1;prev_coin2_=s.coin2;}
void Emulator::advanceMachine(int mc){
    const u64 old=machine_cycles_,neu=old+mc;
    // Scanline-timer callback occurs at every 8th scanline; update all boundaries crossed by this instruction.
    const u64 first=(old/BurgerTimeTiming::MainCyclesPerScanline)+1,last=neu/BurgerTimeTiming::MainCyclesPerScanline;
    for(u64 line=first;line<=last;line++)if((line%8)==0)updateAudioTimerForCycle(line*BurgerTimeTiming::MainCyclesPerScanline);
    machine_cycles_=neu;
    const u64 audioTarget=machine_cycles_/3;while(audio_cpu_.cycles()<audioTarget){audio_cpu_.setIRQ(sound_pending_);audio_cpu_.step();}
    audio_.tickMainCycles(mc);
}
void Emulator::reset(){
    ram_.fill(0);palette_ram_.fill(0);video_ram_.fill(0);color_ram_.fill(0);audio_ram_.fill(0);input_.reset();audio_.reset();video_.reset();
    flip_=audio_nmi_enable_=audio_timer_high_=audio_nmi_combined_=sound_pending_=prev_coin1_=prev_coin2_=false;scroll0_=sound_latch_=0;machine_cycles_=0;next_frame_cycle_=BurgerTimeTiming::MainCyclesPerFrame;frame_count_=0;main_bus_.clearDecrypt();main_cpu_.reset();audio_cpu_.reset();updateAudioTimerForCycle(0);
}
bool Emulator::loadEmbeddedRomSet(std::string& error){
    error.clear();std::size_t n=0;const EmbeddedRomFile*f=embeddedBurgerTimeRomFiles(n);auto find=[&](const char*name,std::size_t sz)->const EmbeddedRomFile*{for(std::size_t i=0;i<n;i++)if(std::strcmp(f[i].name,name)==0&&f[i].size==sz)return &f[i];return nullptr;};
    auto cp=[&](const char*name,std::size_t sz,u8*dst){const auto*r=find(name,sz);if(!r){error=std::string("Embedded ROM missing/wrong size: ")+name;return false;}std::memcpy(dst,r->data,sz);return true;};
    main_rom_.fill(0xff);audio_rom_.fill(0xff);
    if(!cp("aa04.9b",0x1000,&main_rom_[0x1000])||!cp("aa06.13b",0x1000,&main_rom_[0x2000])||!cp("aa05.10b",0x1000,&main_rom_[0x3000])||!cp("aa07.15b",0x1000,&main_rom_[0x4000])||!cp("ab14.12h",0x1000,audio_rom_.data()))return false;
    gfx1_.assign(0x6000,0);gfx2_.assign(0x1800,0);bg_map_.assign(0x800,0);
    const char*g1[]={"aa12.7k","ab13.9k","ab10.10k","ab11.12k","aa8.13k","ab9.15k"};for(int i=0;i<6;i++)if(!cp(g1[i],0x1000,&gfx1_[i*0x1000]))return false;
    const char*g2[]={"ab00.1b","ab01.3b","ab02.4b"};for(int i=0;i<3;i++)if(!cp(g2[i],0x800,&gfx2_[i*0x800]))return false;if(!cp("ab03.6b",0x800,bg_map_.data()))return false;
    video_.prepareGraphics(gfx1_,gfx2_);rom_loaded_=true;reset();return true;
}
void Emulator::runFrame(){if(!rom_loaded_)return;const u64 target=next_frame_cycle_;while(machine_cycles_<target){updateCoins();const int c=main_cpu_.step();advanceMachine(c);}next_frame_cycle_+=BurgerTimeTiming::MainCyclesPerFrame;++frame_count_;video_.render(video_ram_,color_ram_,palette_ram_,scroll0_,flip_,bg_map_);}
}
