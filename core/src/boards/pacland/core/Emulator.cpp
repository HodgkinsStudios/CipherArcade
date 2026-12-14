#include "Emulator.h"
#include <algorithm>

namespace board_pacland {

Emulator::Emulator():loaded_(false),main_irq_enable_(false),mcu_irq_enable_(false),bank_(0),mcu_p1_out_(0xff),mcu_p2_out_(0xff),coin_lockout_(false),main_debt_(0),mcu_debt_(0),watchdog_frames_(0),watchdog_services_(0),watchdog_resets_(0),frames_(0){maincpu_.connect(this);mcu_.connect(this);fg_ram_.fill(0);bg_ram_.fill(0);sprite_ram_.fill(0);mcu_ram_.fill(0);led_.fill(false);coin_counter_level_.fill(false);coin_counter_.fill(0);}

bool Emulator::loadEmbeddedRomSet(std::string& error){if(!loadEmbeddedPaclandROM(rom_,error))return false;video_.setROMs(rom_.fg,rom_.bg,rom_.sprites,rom_.proms);loaded_=true;coldReset();return true;}
void Emulator::coldReset(){fg_ram_.fill(0);bg_ram_.fill(0);sprite_ram_.fill(0);mcu_ram_.fill(0);audio_.reset();video_.reset();input_.reset();bank_=0;main_irq_enable_=mcu_irq_enable_=false;mcu_p1_out_=mcu_p2_out_=0xff;coin_lockout_=false;led_.fill(false);coin_counter_level_.fill(false);coin_counter_.fill(0);main_debt_=mcu_debt_=0;watchdog_frames_=0;watchdog_services_=0;watchdog_resets_=0;frames_=0;maincpu_.setIRQ(false);maincpu_.setFIRQ(false);mcu_.setReset(false);mcu_.setIRQ(false);maincpu_.reset();mcu_.reset();}
void Emulator::reset(){if(!loaded_)return;input_.releaseMomentaryInputs();fg_ram_.fill(0);bg_ram_.fill(0);sprite_ram_.fill(0);mcu_ram_.fill(0);audio_.reset();video_.reset();bank_=0;main_irq_enable_=mcu_irq_enable_=false;mcu_p1_out_=mcu_p2_out_=0xff;coin_lockout_=false;led_.fill(false);coin_counter_level_.fill(false);main_debt_=mcu_debt_=0;watchdog_frames_=0;frames_=0;maincpu_.setIRQ(false);mcu_.setReset(false);mcu_.setIRQ(false);maincpu_.reset();mcu_.reset();}

void Emulator::watchdogReset(){
    ++watchdog_resets_;
    // CUS34A watchdog reset: reset the processors and sound path without
    // pretending that the user performed a power-cycle.
    audio_.reset(); bank_=0; video_.setPaletteBank(0); main_debt_=mcu_debt_=0;
    watchdog_frames_=0; maincpu_.setIRQ(false); maincpu_.setFIRQ(false);
    mcu_.setReset(false); mcu_.setIRQ(false); maincpu_.reset(); mcu_.reset();
}

void Emulator::applyPort1Output(u8 v){
    mcu_p1_out_=v;
    coin_lockout_=(v&0x01)!=0;
    // Hardware counters are active low on P1.1/P1.2; count active edges.
    const bool levels[2]={ (v&0x02)==0, (v&0x04)==0 };
    for(unsigned i=0;i<2;++i){if(levels[i]&&!coin_counter_level_[i])++coin_counter_[i];coin_counter_level_[i]=levels[i];}
}
void Emulator::applyPort2Output(u8 v){mcu_p2_out_=v;led_[0]=(v&0x08)!=0;led_[1]=(v&0x10)!=0;}


u8 Emulator::read6809(u16 a){
    if(a<0x1000) return fg_ram_[a];
    if(a<0x2000) return bg_ram_[a-0x1000];
    if(a<0x3800) return sprite_ram_[a-0x2000];
    if(a>=0x4000&&a<0x6000)return rom_.banked[(std::size_t)(bank_&7)*0x2000+(a-0x4000)];
    if(a>=0x6800&&a<0x6c00)return audio_.readShared(a-0x6800);
    if(a>=0x7800&&a<0x8000){watchdog_frames_=0;++watchdog_services_;return 0x00;} // CUS34A watchdog read/reset
    if(a>=0x8000)return rom_.fixed[a-0x8000];
    return 0xff;
}
void Emulator::write6809(u16 a,u8 v){
    if(a<0x1000){fg_ram_[a]=v;return;}if(a<0x2000){bg_ram_[a-0x1000]=v;return;}if(a<0x3800){sprite_ram_[a-0x2000]=v;return;}
    if(a==0x3800||a==0x3801){u16 s=(u16)(v+((a&1)?256:0));video_.setScroll(0,s);return;}
    if(a==0x3a00||a==0x3a01){u16 s=(u16)(v+((a&1)?256:0));video_.setScroll(1,s);return;}
    if(a==0x3c00){bank_=v&7;video_.setPaletteBank((v>>3)&3);return;}
    if(a>=0x6800&&a<0x6c00){audio_.writeShared(a-0x6800,v);return;}
    if(a>=0x7000&&a<0x8000){main_irq_enable_=a<0x7800;if(!main_irq_enable_)maincpu_.setIRQ(false);return;}
    if(a>=0x8000&&a<0x9000){const bool assertReset=a>=0x8800;mcu_.setReset(assertReset);return;}
    if(a>=0x9000&&a<0xa000){video_.setFlip(a<0x9800);return;}
}

u8 Emulator::read63701(u16 a){
    if(a>=0x1000&&a<0x1400)return audio_.readShared(a-0x1000);
    if(a>=0x8000&&a<0xa000)return rom_.mcu_sub[a-0x8000];
    if(a>=0xc000&&a<0xc800)return mcu_ram_[a-0xc000];
    if(a>=0xd000&&a<0xd004)return input_.multiplexed(a-0xd000);
    if(a>=0xf000)return rom_.mcu_internal[a-0xf000];
    return 0xff;
}
void Emulator::write63701(u16 a,u8 v){
    if(a>=0x1000&&a<0x1400){audio_.writeShared(a-0x1000,v);return;}
    if(a>=0x2000&&a<0x4000){watchdog_frames_=0;++watchdog_services_;return;} // CUS34A watchdog
    if(a>=0x4000&&a<0x8000){mcu_irq_enable_=a<0x6000;if(!mcu_irq_enable_)mcu_.setIRQ(false);return;}
    if(a>=0xc000&&a<0xc800){mcu_ram_[a-0xc000]=v;return;}
}

std::size_t Emulator::fgNonZero() const { return std::count_if(fg_ram_.begin(),fg_ram_.end(),[](u8 v){return v!=0;}); }
std::size_t Emulator::bgNonZero() const { return std::count_if(bg_ram_.begin(),bg_ram_.end(),[](u8 v){return v!=0;}); }
std::size_t Emulator::spriteNonZero() const { return std::count_if(sprite_ram_.begin(),sprite_ram_.end(),[](u8 v){return v!=0;}); }

void Emulator::runFrame(){
    if(!loaded_)return;
    // The board clocks both E-cycles at 1.536 MHz and each raster line is
    // exactly 96 CPU cycles.  One CPU hand-off per line is therefore tighter
    // than the established 6 kHz synchronization quantum while avoiding the
    // previous four-way overscheduling overhead.
    for(int line=0;line<PaclandTiming::VerticalTotal;++line){
        if(line==240){
            // Visible y=16..239 has just completed; vblank IRQs assert here.
            video_.render(fg_ram_,bg_ram_,sprite_ram_);
            if(main_irq_enable_)maincpu_.setIRQ(true);
            if(mcu_irq_enable_)mcu_.setIRQ(true);
        }
        main_debt_+=(int)PaclandTiming::CpuCyclesPerScanline;
        while(main_debt_>0){const int c=maincpu_.step();audio_.tickMainCycles(c);main_debt_-=c;}
        if(mcu_.resetAsserted()) {
            // A reset-held 63701 is suspended; it does not accumulate timer or
            // instruction work that would have to be caught up on release.
            mcu_debt_=0;
        } else {
            mcu_debt_+=(int)PaclandTiming::McuCyclesPerScanline;
            while(mcu_debt_>0){const int c=mcu_.step();mcu_debt_-=c;}
        }
    }
    ++frames_;
    if(++watchdog_frames_>180)watchdogReset();
}


} // namespace board_pacland
