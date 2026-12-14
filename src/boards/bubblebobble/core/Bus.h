#pragma once
#include "Types.h"
#include "../cpu/Z80Bus.h"
#include <array>
#include <vector>
namespace board_bubblebobble {
class BubbleAudio; class BubbleInput; class BubbleVideo; class Z80; class M6801U4;
class Bus : public Z80Bus {
public:
    enum Role { Main, Sub, Sound };
    explicit Bus(Role role=Main);
    void attachRoot(Bus* root);
    void connect(BubbleVideo* video,BubbleAudio* audio,BubbleInput* input,Z80* maincpu,Z80* subcpu,Z80* soundcpu);
    void connectMcu(M6801U4* mcu) { root_->mcu_ = mcu; }
    void powerOnReset();
    void reset();
    bool installROMs(const std::vector<u8>& mainrom,const std::vector<u8>& subrom,const std::vector<u8>& soundrom);
    u8 read8(u16 a) override; void write8(u16 a,u8 v) override;
    u8 ioRead(u16) override{return 0xff;} void ioWrite(u16,u8) override{}
    u8 interruptAcknowledge(u8 requested) override;
    bool watchdogVblank();
    // MC6801U4 board-side callbacks (matching the original Taito wiring).
    u8 mcuReadP1() const; u8 mcuReadP3() const;
    void mcuWriteP1(u8 data); bool mcuWriteP2(u8 data); void mcuWriteP3(u8 data); void mcuWriteP4(u8 data);
    bool subReleased() const; bool soundReleased() const; bool mcuEnabled() const;
    unsigned watchdogCounter() const { return root_->watchdog_vblanks_; }
    u8 bankControl() const { return root_->bank_control_; }
    bool videoEnabled() const { return root_->video_enabled_; }
    // Diagnostic state used by deterministic board-level regression tests.
    bool soundNmiEnabled() const { return root_->sound_nmi_enabled_; }
    bool soundNmiLine() const { return root_->sound_nmi_line_; }
    bool mainToSoundPending() const { return root_->main_to_sound_pending_; }
    bool soundToMainPending() const { return root_->sound_to_main_pending_; }
    const std::array<u8,0x1d00>& videoRam() const{return root_->video_ram_;}
    const std::array<u8,0x300>& objectRam() const{return root_->object_ram_;}
    const std::array<u8,0x200>& paletteRam() const{return root_->palette_ram_;}
    const std::array<u8,0x400>& mcuRam() const{return root_->mcu_ram_;}
    const std::array<u8,0x1800>& sharedRam() const{return root_->shared_ram_;}
private:
    Bus& b(){return *root_;} const Bus& b()const{return *root_;}
    u8 readMain(u16);u8 readSub(u16);u8 readSound(u16);
    void writeMain(u16,u8);void writeSub(u16,u8);void writeSound(u16,u8);
    void updateSoundNmi();
    Role role_; Bus* root_;
    BubbleVideo* video_;BubbleAudio* audio_;BubbleInput* input_;Z80* maincpu_;Z80* subcpu_;Z80* soundcpu_;M6801U4* mcu_;
    std::array<u8,0x30000> main_rom_;std::array<u8,0x8000> sub_rom_,sound_rom_;
    std::array<u8,0x1d00> video_ram_;std::array<u8,0x300> object_ram_;std::array<u8,0x1800> shared_ram_;
    std::array<u8,0x200> palette_ram_;std::array<u8,0x400> mcu_ram_;std::array<u8,0x1000> sound_ram_;
    u8 bank_control_,sound_latch_,sound_to_main_latch_; bool sub_released_,sound_released_,mcu_enabled_,video_enabled_,flip_screen_,sound_nmi_enabled_,sound_nmi_line_,main_to_sound_pending_,sound_to_main_pending_;
    unsigned watchdog_vblanks_;
    u8 mcu_port1_out_,mcu_port2_out_,mcu_port3_out_,mcu_port4_out_,mcu_port3_in_;
};
}
