#pragma once
#include "Types.h"
#include "Bus.h"
#include "../cpu/Z80.h"
#include "../video/GalagaVideo.h"
#include "../audio/GalagaAudio.h"
#include "../input/GalagaInput.h"
#include "../rom/EmbeddedGalagaROM.h"
#include "../custom/Namco51xx.h"
#include "../custom/Namco54xx.h"
#include <array>
#include <string>
namespace board_galaga {
class Emulator {
public:
    Emulator();
    bool loadEmbeddedRomSet(std::string& error);
    void reset();
    void runFrame();
    void runFrames(u64 n){ while(n--) runFrame(); }
    bool romLoaded() const { return rom_loaded_; }
    u64 frameCounter() const { return frame_counter_; }
    GalagaVideo& video(){return video_;} const GalagaVideo& video()const{return video_;}
    GalagaAudio& audio(){return audio_;} const GalagaAudio& audio()const{return audio_;}
    GalagaInput& input(){return input_;} const GalagaInput& input()const{return input_;}
    Z80& cpu(int i){return cpus_[i];} const Z80& cpu(int i)const{return cpus_[i];}
    const Namco51xx& namco51xx() const { return namco51_; }
    const Namco54xx& namco54xx() const { return namco54_; }
    bool exactMcuMode() const { return exact_mcu_mode_; }
    u8 busRead(int cpu,u16 a);
    void busWrite(int cpu,u16 a,u8 v);
private:
    friend class Bus;
    void runCpuTo(int i,u64 target);
    void runMcusTo(u64 target);
    void processTimedEvents();
    void setMiscLatch(int bit,bool state);
    void setVideoLatch(int bit,bool state);
    void customControlWrite(u8 v);
    void customDataWrite(u8 offset,u8 v);
    u8 customDataRead(u8 offset);
    void resetCustomIo();
    void reset51xx();
    void write51xx(u8 v);
    u8 read51xxSystem();
    u8 read51xxPlayer(int player);
    int customHalfPeriod() const;
    std::array<Z80,3> cpus_;
    Bus bus0_,bus1_,bus2_;
    GalagaRomImage rom_;
    std::array<u8,0x800> vram_{};
    std::array<u8,0x400> ram1_{},ram2_{},ram3_{};
    std::array<u8,8> misc_{},video_latch_{};
    GalagaVideo video_; GalagaAudio audio_; GalagaInput input_;
    Namco51xx namco51_; Namco54xx namco54_;
    bool rom_loaded_=false;
    std::array<u64,3> cpu_time_{{0,0,0}};
    u64 machine_cycle_=0,frame_counter_=0,next_vblank_=0,next_vblank_end_=0,next_sound_nmi_=0,next_custom_edge_=~u64(0);
    u64 mcu_sync_cycle_=0;
    std::array<s64,2> mcu_clock_credit_{{0,0}};
    bool sound_nmi_second_=false,custom_timer_state_=false,custom_read_stretch_=false;
    bool exact_mcu_mode_=true;
    u8 mcu51_board_output_=0;
    u8 custom_command_=0x10;
    std::array<u8,16> custom_data_{};
    int io_mode_=0,credits_=0;
    int left_coin_per_credit_=0,left_credit_per_coins_=0,right_coin_per_credit_=0,right_credit_per_coins_=0;
    int left_coin_accum_=0,right_coin_accum_=0,coinage_fetch_remaining_=0,coinage_fetch_index_=0;
    bool start_enable_=false,joystick_remap_=false;
    u8 previous_system_=0xff,previous_player1_=0xff,previous_player2_=0xff;
    int watchdog_vblanks_=8;
    bool watchdog_reset_pending_=false;
};
}
