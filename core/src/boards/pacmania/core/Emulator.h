#pragma once

#include "Types.h"
#include "../cpu/M6809.h"
#include "../cpu/M6801.h"
#include "../video/PacmanVideo.h"
#include "../audio/PacmanAudio.h"
#include "../input/PacmanInput.h"
#include "../rom/EmbeddedPacmaniaROM.h"
#include <array>
#include <string>

namespace board_pacmania {

class Emulator {
public:
    Emulator();

    bool initialize(std::string& error); bool loadEmbeddedRomSet(std::string& e){return initialize(e);}
    void reset();
    void runFrame();

    bool romLoaded() const { return rom_loaded_; }
    PacmanVideo& video() { return video_; }
    const PacmanVideo& video() const { return video_; }
    PacmanAudio& audio() { return audio_; }
    const PacmanAudio& audio() const { return audio_; }
    PacmanInput& input() { return input_; }
    const PacmanInput& input() const { return input_; }

    u64 frameCount() const { return frame_count_; }
    u16 mainPC() const { return main_cpu_.pc(); }
    u16 subPC() const { return sub_cpu_.pc(); }
    u16 soundPC() const { return sound_cpu_.pc(); }
    u16 mcuPC() const { return mcu_.pc(); }
    bool subsystemReleased() const { return sub_released_; }
    u64 mainUnsupportedOpcodes() const { return main_cpu_.unsupportedOpcodes(); }
    u64 subUnsupportedOpcodes() const { return sub_cpu_.unsupportedOpcodes(); }
    u64 soundUnsupportedOpcodes() const { return sound_cpu_.unsupportedOpcodes(); }
    u64 mcuUnsupportedOpcodes() const { return mcu_.unsupportedOpcodes(); }

    bool loadNvram(const std::string& path, std::string& error);
    bool saveNvram(const std::string& path, std::string& error) const;

private:
    static u8 mainReadThunk(void* context,u16 address);
    static void mainWriteThunk(void* context,u16 address,u8 data);
    static u8 subReadThunk(void* context,u16 address);
    static void subWriteThunk(void* context,u16 address,u8 data);
    static u8 soundReadThunk(void* context,u16 address);
    static void soundWriteThunk(void* context,u16 address,u8 data);
    static u8 mcuReadThunk(void* context,u16 address);
    static void mcuWriteThunk(void* context,u16 address,u8 data);
    u8 cpuRead(int cpu, u16 address);
    void cpuWrite(int cpu, u16 address, u8 data);
    u8 virtualRead(u32 address);
    void virtualWrite(u32 address, u8 data);
    void c117RegisterWrite(int cpu, u16 address, u8 data);

    u8 soundRead(u16 address);
    void soundWrite(u16 address, u8 data);
    u8 mcuRead(u16 address);
    void mcuWrite(u16 address, u8 data);

    u8 c116Read(u16 offset) const;
    void c116Write(u16 offset, u8 data);
    u8 keyRead(u16 offset);
    void keyWrite(u16 offset, u8 data);
    u8 playerPort(bool player2) const;
    u8 coinPort() const;
    void setSubsystemRelease(bool released);
    void copySpritesIfRequested();
    void run6809Budget(M6809& cpu, int cycles, int& credit);
    void run6801Budget(M6801& cpu, int cycles, int& credit);
    void tickMcuTimer(int cycles);
    void rescheduleMcuCompare();
    void rescheduleMcuOverflow();
    void resetMcuPeripherals();
    void updateMcuInternalIrq();
    void kickWatchdog(int cpu);
    void tickWatchdogFrame();
    u8 mcuInternalRead(u8 address);
    void mcuInternalWrite(u8 address,u8 data);
    void ymWriteData(u8 data);
    void tickYmTimers(int audioSamples);
    void updateYmIrq();

    PacmaniaRomRegions rom_;
    M6809 main_cpu_, sub_cpu_, sound_cpu_;
    M6801 mcu_;
    PacmanVideo video_;
    PacmanAudio audio_;
    PacmanInput input_;

    std::array<std::array<u32,8>,2> mmu_;
    std::array<u8,0x8000> work_ram_;
    std::array<u8,0x800> scratch_ram_;
    std::array<u8,0x800> sprite_ram_;
    std::array<u8,0x8000> video_ram_;
    std::array<u8,0x20> video_control_;
    std::array<u8,0x2000> pal_r_, pal_g_, pal_b_;
    std::array<u16,8> c116_regs_;
    std::array<u8,0x400> cus30_ram_;
    std::array<u8,0x800> tri_ram_;
    std::array<u8,0x2000> sound_ram_;
    std::array<u8,0x800> nvram_;
    std::array<u8,0x100> mcu_internal_;
    u8 mcu_tcsr_, mcu_pending_tcsr_, mcu_counter_latch_, mcu_ram_ctrl_;
    u16 mcu_counter_, mcu_output_compare_, mcu_input_capture_;
    u64 mcu_counter_ext_, mcu_compare_next_ext_, mcu_overflow_next_ext_;

    std::array<u8,5> key_;
    u32 key_quotient_, key_remainder_, key_numerator_high_;
    int sound_bank_, mcu_bank_;
    u8 ym_address_, ym_data_;
    std::array<u8,256> ym_regs_;
    u8 ym_status_, ym_control_;
    u64 ym_timer_a_phase_, ym_timer_b_phase_;
    int ym_timer_a_counter_, ym_timer_b_counter_;
    s64 ym_busy_clock_units_;
    bool ym_timer_a_running_, ym_timer_b_running_;
    bool sub_released_, sprite_copy_pending_, rom_loaded_;
    int main_cycle_credit_, sub_cycle_credit_, sound_cycle_credit_, mcu_cycle_credit_;
    u8 mcu_patch_data_;
    u8 watchdog_mask_;
    bool watchdog_active_;
    u64 watchdog_elapsed_master_clocks_;
    u64 frame_count_;
};

} // namespace board_pacmania
