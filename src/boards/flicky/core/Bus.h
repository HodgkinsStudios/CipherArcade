#pragma once
#include "Types.h"
#include "../cpu/Z80Bus.h"
#include <array>
#include <vector>
namespace board_flicky {
class FlickyVideo; class FlickyAudio; class FlickyInput; class Z80;
class Bus : public Z80Bus {
public:
    Bus();
    void connect(FlickyVideo*,FlickyAudio*,FlickyInput*,Z80* soundCpu);
    void powerOnReset(); void reset();
    bool installProgramROM(const std::vector<u8>& encrypted);
    u8 read8(u16); u8 readOpcode(u16); int opcodeFetchExtraTStates();
    int memoryAccessExtraTStates(u16 address, bool write, u64 cpuTotalCycles);
    void write8(u16,u8);
    u8 ioRead(u16); void ioWrite(u16,u8); u8 interruptAcknowledge(u8 v){return v;}
    const std::array<u8,0x1000>& workRam()const{return work_;}
    const std::array<u8,0x800>& spriteRam()const{return sprite_;}
    const std::array<u8,0x800>& paletteRam()const{return palette_;}
    const std::array<u8,0x1000>& videoRam()const{return video_;}
    void renderVideo();
    void setMachineCycle(u64 cycle){current_machine_cycle_=cycle;}
    u8 videoMode() const { return video_mode_; }
    u8 soundCommand() const { return pio_output_[0]; }
    u8 soundDataRead();
private:
    void decrypt3155051(const std::vector<u8>& encrypted);
    void pioControlWrite(int port, u8 data);
    u8 pioControlRead() const;
    void pioDataWrite(int port, u8 data);
    u8 pioDataRead(int port);
    u8 pioPortRead(int port) const;
    void pioSetReady(int port, bool state);
    void pioStrobe(int port, bool state);
    void pioOutputCallback(int port, u8 data);
    void renderVideoPartialCurrent();
    std::array<u8,0x8000> rom_data_,rom_opcode_;
    std::array<u8,0x1000> work_; std::array<u8,0x800> sprite_,palette_; std::array<u8,0x1000> video_;
    std::array<u8,64> mix_collision_; std::array<u8,1024> sprite_collision_;
    u8 mix_summary_,sprite_summary_,video_mode_;
    u8 m1_phase_;
    u64 current_machine_cycle_;
    std::array<u8,2> pio_mode_,pio_output_,pio_input_,pio_next_,pio_icw_,pio_ior_,pio_mask_;
    std::array<bool,2> pio_ready_,pio_strobe_;
    FlickyVideo* video_dev_; FlickyAudio* audio_; FlickyInput* input_; Z80* sound_cpu_;
};

class SoundBus : public Z80Bus {
public:
    SoundBus();
    void connect(Bus*,FlickyAudio*,Z80* soundCpu); void reset(); bool installROM(const std::vector<u8>&);
    u8 read8(u16); void write8(u16,u8); u8 ioRead(u16){return 0xff;} void ioWrite(u16,u8){};
    u64 readyUntil() const { return psg_ready_until_[0] > psg_ready_until_[1] ? psg_ready_until_[0] : psg_ready_until_[1]; }
private:
    void startPsgReadyDelay(int chip);
    Bus* main_; FlickyAudio* audio_; Z80* sound_cpu_;
    std::array<u8,0x8000> rom_; std::array<u8,0x800> ram_;
    std::array<u64,2> psg_ready_until_;
};
}
