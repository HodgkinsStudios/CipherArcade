#pragma once
#include "Types.h"
#include "../cpu/M68000.h"
#include "../cpu/Z80Bus.h"
#include "../protection/RainbowCChip.h"
#include <array>
#include <vector>
namespace board_rainbowislands {
class RainbowInput; class RainbowAudio; class Z80;
class Bus : public M68000Bus, public Z80Bus {
public:
 Bus();
 void attach(RainbowInput* in,RainbowAudio* au,Z80* z80){input_=in;audio_=au;z80_=z80;}
 void install(const std::vector<u8>& main,const std::vector<u8>& sound);
 void reset(); void cchipTick();
 u8 read8(u32 a) override; u16 read16(u32 a) override; void write8(u32 a,u8 v) override; void write16(u32 a,u16 v) override;
 u8 read8(u16 a) override; void write8(u16 a,u8 v) override; u8 ioRead(u16) override{return 0xff;} void ioWrite(u16,u8) override{}
 const std::array<u8,0x10000>& tileRam()const{return tile_;} const std::array<u8,0x4000>& spriteRam()const{return sprite_;}
 const std::array<u8,0x1000>& paletteRam()const{return palette_;}
 s16 scrollX(int l)const{return scrollx_[l&1];} s16 scrollY(int l)const{return scrolly_[l&1];} u16 tileCtrl(int n=0)const{return tilectrl_[n&1];} u8 spritePaletteBank()const{return sprite_bank_;}
 u64 unmappedReads()const{return unmapped_reads_;} u64 unmappedWrites()const{return unmapped_writes_;}
 bool soundResetAsserted()const{return sound_reset_asserted_;}
 bool soundNmiLine()const{return sound_nmi_line_;}
 u64 soundNmiAssertions()const{return sound_nmi_assertions_;}
 u64 soundResetAssertions()const{return sound_reset_assertions_;}
private:
 std::vector<u8> mainrom_,soundrom_; std::array<u8,0x4000> mainram_; std::array<u8,0x3000> extraram_,soundram_; std::array<u8,0x1000> palette_; std::array<u8,0x10000> tile_; std::array<u8,0x4000> sprite_;
 RainbowCChip cchip_; u8 soundbank_,sprite_bank_;
 u16 scrollx_raw_[2],scrolly_raw_[2];
 s16 scrollx_[2],scrolly_[2];
 u16 tilectrl_[2];
 RainbowInput*input_;RainbowAudio*audio_;Z80*z80_;u64 unmapped_reads_,unmapped_writes_;
 u8 main_mode_,sub_mode_,syt_status_; bool sound_nmi_enabled_,sound_reset_asserted_,sound_nmi_line_;
 u64 sound_nmi_assertions_,sound_reset_assertions_;
 std::array<u8,4> slave_data_,master_data_;
 void updateSoundNmi(); void masterPort(u8); void masterCommWrite(u8); u8 masterCommRead();
 void slavePort(u8); void slaveCommWrite(u8); u8 slaveCommRead();
 u8 mainRead8(u32 a);void mainWrite8(u32 a,u8 v);
};
}
