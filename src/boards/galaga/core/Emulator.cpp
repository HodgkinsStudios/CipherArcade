#include "Emulator.h"
#include "Timing.h"
#include <algorithm>
#include <limits>

namespace board_galaga {
namespace {
constexpr u64 kNever=std::numeric_limits<u64>::max();
constexpr u64 k06xxBaseCpuCycles=64;
constexpr s64 kMainCyclesPerMcuCycle=12; // 3.072 MHz / (1.536 MHz / 6)
const u8 kJoystickMap[16]={8,8,8,5,8,8,7,6,8,3,8,4,1,2,0,8};
}

Emulator::Emulator():bus0_(*this,0),bus1_(*this,1),bus2_(*this,2){
    cpus_[0].connectBus(&bus0_);cpus_[1].connectBus(&bus1_);cpus_[2].connectBus(&bus2_);

    // Exact Namco 51XX physical pin wiring. The MB8843 sees IN0/IN1 as
    // four independent 4-bit R ports.
    namco51_.setInputCallback([this](int n)->u8{
        const u8 in0=input_.in0Port(),in1=input_.in1Port();
        switch(n&3){
            case 0:return static_cast<u8>(in0&0x0f);
            case 1:return static_cast<u8>((in0>>4)&0x0f);
            case 2:return static_cast<u8>(in1&0x0f);
            default:return static_cast<u8>((in1>>4)&0x0f);
        }
    });
    namco51_.setOutputCallback([this](u8 data){mcu51_board_output_=data;});
    namco54_.setOutputCallback([this](u8 o0,u8 o1,u8 o2){audio_.set54xxExactOutputs(o0,o1,o2);});
}

bool Emulator::loadEmbeddedRomSet(std::string& error){
    if(!loadEmbeddedGalagaROM(rom_,error))return false;
    video_.setRoms(rom_.chars,rom_.sprites,rom_.palette,rom_.charLookup,rom_.spriteLookup);
    if(!video_.graphicsDecodeValid()){
        error="Galaga graphics layout self-check failed (character/sprite bit ordering)";
        return false;
    }
    audio_.setWaveformPROM(rom_.waveform);
    namco51_.setProgram(rom_.mcu51);
    namco54_.setProgram(rom_.mcu54);
    audio_.set54xxExactMode(exact_mcu_mode_);
    rom_loaded_=true;
    reset();
    return true;
}

void Emulator::reset51xx(){
    io_mode_=0;credits_=0;left_coin_per_credit_=left_credit_per_coins_=right_coin_per_credit_=right_credit_per_coins_=0;
    left_coin_accum_=right_coin_accum_=0;coinage_fetch_remaining_=coinage_fetch_index_=0;start_enable_=false;joystick_remap_=false;
    previous_system_=input_.systemPort();previous_player1_=input_.player1Port();previous_player2_=input_.player2Port();
}

void Emulator::resetCustomIo(){
    custom_command_=0x10;custom_data_.fill(0);next_custom_edge_=kNever;custom_timer_state_=false;custom_read_stretch_=false;
    mcu_sync_cycle_=machine_cycle_;mcu_clock_credit_={{0,0}};mcu51_board_output_=0;
    namco51_.chipSelect(false);namco54_.chipSelect(false);
    namco51_.resetLine(false);namco54_.resetLine(false);
    reset51xx();audio_.reset54xx();audio_.set54xxExactMode(exact_mcu_mode_);
}

void Emulator::reset(){
    for(auto& c:cpus_) c.reset();
    cpu_time_={{0,0,0}};
    machine_cycle_=0;
    frame_counter_=0;
    vram_.fill(0); ram1_.fill(0); ram2_.fill(0); ram3_.fill(0);
    misc_.fill(0); video_latch_.fill(0);
    input_.reset();video_.reset();audio_.reset();audio_.setWaveformPROM(rom_.waveform);audio_.setEnabled(true);audio_.set54xxExactMode(exact_mcu_mode_);resetCustomIo();
    next_vblank_=GalagaTiming::VblankStartCpuCycle;
    next_vblank_end_=GalagaTiming::CpuCyclesPerFrame;
    next_sound_nmi_=64*GalagaTiming::CpuCyclesPerScanline;sound_nmi_second_=false;watchdog_vblanks_=8;watchdog_reset_pending_=false;
}

void Emulator::runCpuTo(int i,u64 target){
    if(i>0&&!misc_[3]){cpu_time_[i]=target;return;}
    while(cpu_time_[i]<target){const int t=cpus_[i].step();if(t<=0){cpu_time_[i]=target;break;}cpu_time_[i]+=static_cast<u64>(t);}
}

void Emulator::runMcusTo(u64 target){
    if(!exact_mcu_mode_||target<=mcu_sync_cycle_)return;
    const s64 delta=static_cast<s64>(target-mcu_sync_cycle_);
    mcu_sync_cycle_=target;
    mcu_clock_credit_[0]+=delta;mcu_clock_credit_[1]+=delta;

    if(namco51_.resetAsserted())mcu_clock_credit_[0]%=kMainCyclesPerMcuCycle;
    else while(mcu_clock_credit_[0]>=kMainCyclesPerMcuCycle){const int used=namco51_.step();mcu_clock_credit_[0]-=static_cast<s64>(used)*kMainCyclesPerMcuCycle;}

    if(namco54_.resetAsserted())mcu_clock_credit_[1]%=kMainCyclesPerMcuCycle;
    else while(mcu_clock_credit_[1]>=kMainCyclesPerMcuCycle){const int used=namco54_.step();mcu_clock_credit_[1]-=static_cast<s64>(used)*kMainCyclesPerMcuCycle;}
}

int Emulator::customHalfPeriod() const{const int shifts=(custom_command_>>5)&7;if(!shifts)return 0;return 32*(1<<shifts);}

void Emulator::processTimedEvents(){
    while(machine_cycle_>=next_sound_nmi_){
        if(!misc_[2]&&misc_[3])cpus_[2].requestNmi();
        if(!sound_nmi_second_){next_sound_nmi_+=128*GalagaTiming::CpuCyclesPerScanline;sound_nmi_second_=true;}
        else{next_sound_nmi_+=(GalagaTiming::VerticalTotal-192+64)*GalagaTiming::CpuCyclesPerScanline;sound_nmi_second_=false;}
    }
    while(machine_cycle_>=next_vblank_){
        // The visible 224-line raster has just completed.  Match the reference
        // driver's frame update point here instead of rendering after the full
        // 264-line frame; writes made during VBLANK therefore affect the next
        // picture rather than leaking one frame early into the one just drawn.
        video_.render(vram_,ram1_,ram2_,ram3_,video_latch_);
        if(exact_mcu_mode_)namco51_.vblank(true);
        if(misc_[0])cpus_[0].requestIrq(0xff);
        if(misc_[1]&&misc_[3])cpus_[1].requestIrq(0xff);
        if(watchdog_vblanks_>0&&--watchdog_vblanks_==0)watchdog_reset_pending_=true;
        next_vblank_+=GalagaTiming::CpuCyclesPerFrame;
    }
    while(machine_cycle_>=next_vblank_end_){
        if(exact_mcu_mode_)namco51_.vblank(false);
        // Galaga's 05XX scroll/set/enable inputs are sampled at the falling
        // VBLANK edge (the start of the next visible frame).  Keep that state
        // inside GalagaVideo until the next VBLANK-start render.
        video_.advanceStars(video_latch_);
        next_vblank_end_+=GalagaTiming::CpuCyclesPerFrame;
    }
    while(next_custom_edge_!=kNever&&machine_cycle_>=next_custom_edge_){
        custom_timer_state_=!custom_timer_state_;
        if(custom_timer_state_){
            if(exact_mcu_mode_)namco51_.rw((custom_command_&0x10)!=0);
            if(!custom_read_stretch_)cpus_[0].requestNmi();
            custom_read_stretch_=false;
        }
        if(exact_mcu_mode_){
            namco51_.chipSelect((custom_command_&0x01)!=0&&custom_timer_state_);
            namco54_.chipSelect((custom_command_&0x08)!=0&&custom_timer_state_);
        }
        const int hp=customHalfPeriod();
        if(hp<=0){next_custom_edge_=kNever;custom_timer_state_=false;namco51_.chipSelect(false);namco54_.chipSelect(false);break;}
        next_custom_edge_+=static_cast<u64>(hp);
    }
}

void Emulator::runFrame(){
    if(!rom_loaded_) return;
    const u64 end=machine_cycle_+GalagaTiming::CpuCyclesPerFrame;
    while(machine_cycle_<end){
        // 12 main cycles = one MB8843/MB8844 instruction clock. This fine
        // interleave materially improves 06XX/MCU/audio ordering over Pass 2.
        u64 next=std::min(end,machine_cycle_+12);
        if(next_sound_nmi_>machine_cycle_)next=std::min(next,next_sound_nmi_);
        if(next_vblank_>machine_cycle_)next=std::min(next,next_vblank_);
        if(next_vblank_end_>machine_cycle_)next=std::min(next,next_vblank_end_);
        if(next_custom_edge_!=kNever&&next_custom_edge_>machine_cycle_)next=std::min(next,next_custom_edge_);
        runCpuTo(0,next);runCpuTo(1,next);runCpuTo(2,next);
        audio_.tick(static_cast<int>(next-machine_cycle_));
        runMcusTo(next);
        machine_cycle_=next;
        if(machine_cycle_>=next_sound_nmi_ || machine_cycle_>=next_vblank_ ||
           machine_cycle_>=next_vblank_end_ ||
           (next_custom_edge_!=kNever && machine_cycle_>=next_custom_edge_))
            processTimedEvents();
        if(watchdog_reset_pending_){reset();return;}
    }
    ++frame_counter_;
}

u8 Emulator::busRead(int cpu,u16 a){
    if(a<0x4000){if(cpu==0)return rom_.main[a];if(cpu==1)return rom_.sub[a];return rom_.sound[a];}
    if(a>=0x6800&&a<=0x6807){const int bit=a&7;return static_cast<u8>(((input_.dipB()>>bit)&1)|(((input_.dipA()>>bit)&1)<<1));}
    if(a>=0x7000&&a<=0x70ff){if(cpu>=0&&cpu<3)runMcusTo(std::max(machine_cycle_,cpu_time_[cpu]));return customDataRead(static_cast<u8>(a&0xff));}
    if(a==0x7100) return custom_command_;
    if(a>=0x8000&&a<=0x87ff) return vram_[a-0x8000];
    if(a>=0x8800&&a<=0x8bff) return ram1_[a-0x8800];
    if(a>=0x9000&&a<=0x93ff) return ram2_[a-0x9000];
    if(a>=0x9800&&a<=0x9bff) return ram3_[a-0x9800];
    return 0xff;
}

void Emulator::setMiscLatch(int bit,bool state){
    const bool old=misc_[bit]!=0;misc_[bit]=state?1:0;
    if(bit==0&&!state)cpus_[0].clearIrq();
    if(bit==1&&!state)cpus_[1].clearIrq();
    if(bit==3&&old!=state){
        if(!state){cpus_[1].reset();cpus_[2].reset();namco51_.resetLine(false);namco54_.resetLine(false);reset51xx();audio_.reset54xx();audio_.set54xxExactMode(exact_mcu_mode_);}
        else if(exact_mcu_mode_){namco51_.resetLine(true);namco54_.resetLine(true);}
    }
}
void Emulator::setVideoLatch(int bit,bool state){video_latch_[bit]=state?1:0;}

void Emulator::busWrite(int cpu,u16 a,u8 v){
    const u64 eventCycle=(cpu>=0&&cpu<3)?std::max(machine_cycle_,cpu_time_[cpu]):machine_cycle_;
    if(a>=0x6800&&a<=0x681f){audio_.writeRegister(static_cast<u8>(a-0x6800),v);return;}
    if(a>=0x6820&&a<=0x6827){runMcusTo(eventCycle);setMiscLatch(a&7,(v&1)!=0);return;}
    if(a==0x6830){watchdog_vblanks_=8;watchdog_reset_pending_=false;return;}
    if(a>=0x7000&&a<=0x70ff){runMcusTo(eventCycle);customDataWrite(static_cast<u8>(a&0xff),v);return;}
    if(a==0x7100){runMcusTo(eventCycle);customControlWrite(v);return;}
    if(a>=0x8000&&a<=0x87ff){vram_[a-0x8000]=v;return;}
    if(a>=0x8800&&a<=0x8bff){ram1_[a-0x8800]=v;return;}
    if(a>=0x9000&&a<=0x93ff){ram2_[a-0x9000]=v;return;}
    if(a>=0x9800&&a<=0x9bff){ram3_[a-0x9800]=v;return;}
    if(a>=0xa000&&a<=0xa007)setVideoLatch(a&7,(v&1)!=0);
}

void Emulator::customControlWrite(u8 v){
    const int oldHp=customHalfPeriod();
    custom_command_=v;
    const int hp=customHalfPeriod();
    if(hp<=0){
        next_custom_edge_=kNever;custom_timer_state_=false;custom_read_stretch_=false;
        if(exact_mcu_mode_){namco51_.chipSelect(false);namco54_.chipSelect(false);}
        return;
    }
    if(oldHp<=0)custom_timer_state_=false;
    custom_read_stretch_=(v&0x10)!=0;
    next_custom_edge_=((machine_cycle_/k06xxBaseCpuCycles)+1)*k06xxBaseCpuCycles;
    // busWrite can happen a few cycles ahead of machine_cycle_ inside a Z80
    // instruction; never schedule an edge before that instruction began.
    if(next_custom_edge_<=mcu_sync_cycle_)next_custom_edge_=((mcu_sync_cycle_/k06xxBaseCpuCycles)+1)*k06xxBaseCpuCycles;
}

// Accuracy-Pass-2 HLE retained for differential/debug fallback only.
void Emulator::write51xx(u8 v){
    v&=7;if(coinage_fetch_remaining_>0){++coinage_fetch_index_;switch(coinage_fetch_index_){case 1:left_coin_per_credit_=v;break;case 2:left_credit_per_coins_=v;break;case 3:right_coin_per_credit_=v;break;case 4:right_credit_per_coins_=v;break;default:break;}--coinage_fetch_remaining_;return;}
    switch(v){case 0:break;case 1:coinage_fetch_remaining_=4;coinage_fetch_index_=0;break;case 2:io_mode_=1;start_enable_=true;break;case 3:joystick_remap_=false;break;case 4:joystick_remap_=true;break;case 5:reset51xx();break;default:break;}
}
u8 Emulator::read51xxPlayer(int player){
    const u8 physical=(player==1)?input_.player1Port():input_.player2Port();u8& previous=(player==1)?previous_player1_:previous_player2_;u8 joy=physical&0x0f;if(joystick_remap_)joy=kJoystickMap[joy];
    const bool now=(physical&0x10)==0,before=(previous&0x10)==0;u8 fireBits;if(now&&!before)fireBits=0x00;else if(now)fireBits=0x10;else fireBits=0x30;previous=physical;return static_cast<u8>(joy|fireBits);
}
u8 Emulator::read51xxSystem(){
    const u8 sys=input_.systemPort();if(io_mode_==0){previous_system_=sys;return sys;}const u8 falling=static_cast<u8>(previous_system_&~sys);
    if(left_coin_per_credit_>0){
        if((falling&0x10)&&credits_<99){++left_coin_accum_;if(left_coin_accum_>=left_coin_per_credit_){credits_=std::min(99,credits_+std::max(1,left_credit_per_coins_));left_coin_accum_-=left_coin_per_credit_;}}
        if((falling&0x20)&&credits_<99){++right_coin_accum_;const int needed=std::max(1,right_coin_per_credit_);if(right_coin_accum_>=needed){credits_=std::min(99,credits_+std::max(1,right_credit_per_coins_));right_coin_accum_-=needed;}}
        if((falling&0x40)&&credits_<99)++credits_;
    }else credits_=100;
    if(start_enable_){if((falling&0x04)&&credits_>=1)--credits_;else if((falling&0x08)&&credits_>=2)credits_-=2;}
    previous_system_=sys;if((sys&0x80)==0)return 0xbb;return static_cast<u8>(((credits_/10)<<4)|(credits_%10));
}

void Emulator::customDataWrite(u8 off,u8 v){
    custom_data_[off&15]=v;
    if(exact_mcu_mode_){
        if(custom_command_&0x10)return; // writes while 06XX is in read mode are ignored
        if(custom_command_&0x01)namco51_.write(v);
        if(custom_command_&0x08)namco54_.write(v);
        return;
    }
    switch(custom_command_&0x0f){case 0x01:write51xx(v);break;case 0x08:audio_.write54xx(v);break;default:break;}
}

u8 Emulator::customDataRead(u8 off){
    if(exact_mcu_mode_){
        if(!(custom_command_&0x10))return 0;
        u8 result=0xff;
        if(custom_command_&0x01)result=static_cast<u8>(result&namco51_.read());
        return result;
    }
    if((custom_command_&0x0f)!=0x01)return 0xff;
    switch(off&0x0f){case 0:return read51xxSystem();case 1:return read51xxPlayer(1);case 2:return read51xxPlayer(2);default:return 0xff;}
}

} // namespace board_galaga
