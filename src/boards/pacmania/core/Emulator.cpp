#include "Emulator.h"
#include "Timing.h"
#include <algorithm>
#include <cstring>
#include <fstream>
#include <cstdio>

namespace board_pacmania {

Emulator::Emulator()
    : mcu_tcsr_(0), mcu_pending_tcsr_(0), mcu_counter_latch_(0), mcu_ram_ctrl_(0x40),
      mcu_counter_(0), mcu_output_compare_(0xffff), mcu_input_capture_(0),
      mcu_counter_ext_(0), mcu_compare_next_ext_(0xffff), mcu_overflow_next_ext_(0xffff),
      key_quotient_(0), key_remainder_(0), key_numerator_high_(0),
      sound_bank_(0), mcu_bank_(0), ym_address_(0), ym_data_(0),
      ym_status_(0), ym_control_(0), ym_timer_a_phase_(0), ym_timer_b_phase_(0),
      ym_timer_a_counter_(0), ym_timer_b_counter_(0), ym_busy_clock_units_(0),
      ym_timer_a_running_(false), ym_timer_b_running_(false),
      sub_released_(false), sprite_copy_pending_(false), rom_loaded_(false),
      main_cycle_credit_(0), sub_cycle_credit_(0), sound_cycle_credit_(0), mcu_cycle_credit_(0),
      mcu_patch_data_(0), watchdog_mask_(0), watchdog_active_(false), watchdog_elapsed_master_clocks_(0), frame_count_(0) {
    main_cpu_.setBus(this,&Emulator::mainReadThunk,&Emulator::mainWriteThunk);
    sub_cpu_.setBus(this,&Emulator::subReadThunk,&Emulator::subWriteThunk);
    sound_cpu_.setBus(this,&Emulator::soundReadThunk,&Emulator::soundWriteThunk);
    mcu_.setBus(this,&Emulator::mcuReadThunk,&Emulator::mcuWriteThunk);
}

u8 Emulator::mainReadThunk(void* c,u16 a){return static_cast<Emulator*>(c)->cpuRead(0,a);}
void Emulator::mainWriteThunk(void* c,u16 a,u8 d){static_cast<Emulator*>(c)->cpuWrite(0,a,d);}
u8 Emulator::subReadThunk(void* c,u16 a){return static_cast<Emulator*>(c)->cpuRead(1,a);}
void Emulator::subWriteThunk(void* c,u16 a,u8 d){static_cast<Emulator*>(c)->cpuWrite(1,a,d);}
u8 Emulator::soundReadThunk(void* c,u16 a){return static_cast<Emulator*>(c)->soundRead(a);}
void Emulator::soundWriteThunk(void* c,u16 a,u8 d){static_cast<Emulator*>(c)->soundWrite(a,d);}
u8 Emulator::mcuReadThunk(void* c,u16 a){return static_cast<Emulator*>(c)->mcuRead(a);}
void Emulator::mcuWriteThunk(void* c,u16 a,u8 d){static_cast<Emulator*>(c)->mcuWrite(a,d);}

bool Emulator::initialize(std::string& error) {
    if (!EmbeddedPacmaniaROM::buildRegions(rom_, error)) return false;
    video_.setROMs(rom_.chars, rom_.mask, rom_.sprites);
    // System 1 uses battery-backed/NVRAM storage. A fresh machine powers up
    // with zero-filled NVRAM, but reset does not erase it.
    nvram_.fill(0);
    rom_loaded_ = true;
    reset();
    error.clear();
    return true;
}

bool Emulator::loadNvram(const std::string& path, std::string& error) {
    error.clear();
    std::ifstream in(path.c_str(), std::ios::binary);
    if (!in) return true; // first run: all-zero NVRAM is the hardware default
    std::array<u8,0x800> image;
    in.read(reinterpret_cast<char*>(image.data()), static_cast<std::streamsize>(image.size()));
    if (in.gcount() != static_cast<std::streamsize>(image.size())) {
        error = "Pac-Mania NVRAM file has the wrong size: " + path;
        return false;
    }
    char extra = 0;
    if (in.read(&extra,1)) {
        error = "Pac-Mania NVRAM file has trailing data: " + path;
        return false;
    }
    nvram_ = image;
    return true;
}

bool Emulator::saveNvram(const std::string& path, std::string& error) const {
    error.clear();
    const std::string temp = path + ".tmp";
    {
        std::ofstream out(temp.c_str(), std::ios::binary | std::ios::trunc);
        if (!out) { error = "Could not write Pac-Mania NVRAM: " + temp; return false; }
        out.write(reinterpret_cast<const char*>(nvram_.data()), static_cast<std::streamsize>(nvram_.size()));
        out.flush();
        if (!out) { error = "Failed while writing Pac-Mania NVRAM: " + temp; std::remove(temp.c_str()); return false; }
    }
    if (std::rename(temp.c_str(), path.c_str()) != 0) {
        std::remove(temp.c_str());
        error = "Could not replace Pac-Mania NVRAM: " + path;
        return false;
    }
    return true;
}

void Emulator::reset() {
    if (!rom_loaded_) return;
    work_ram_.fill(0); scratch_ram_.fill(0); sprite_ram_.fill(0); video_ram_.fill(0);
    video_control_.fill(0); pal_r_.fill(0); pal_g_.fill(0); pal_b_.fill(0); c116_regs_.fill(0);
    cus30_ram_.fill(0); tri_ram_.fill(0); sound_ram_.fill(0); mcu_internal_.fill(0);
    resetMcuPeripherals();
    key_.fill(0); key_quotient_=key_remainder_=key_numerator_high_=0;
    sound_bank_=mcu_bank_=0; ym_address_=ym_data_=0;
    ym_regs_.fill(0); ym_status_=ym_control_=0; ym_timer_a_phase_=ym_timer_b_phase_=0;
    ym_timer_a_counter_=ym_timer_b_counter_=0; ym_busy_clock_units_=0;
    ym_timer_a_running_=ym_timer_b_running_=false;
    sprite_copy_pending_=false; mcu_patch_data_=0;
    watchdog_mask_=0; watchdog_active_=false; watchdog_elapsed_master_clocks_=0;
    main_cycle_credit_=sub_cycle_credit_=sound_cycle_credit_=mcu_cycle_credit_=0;
    // A board reset releases momentary controls but does not move the physical
    // DIP switches or cabinet straps. PacmanInput starts at all-off on power-up.
    input_.releaseMomentaryInputs();
    audio_.reset(); video_.reset(); frame_count_=0;

    for (int c=0;c<2;c++) for(int b=0;b<8;b++) mmu_[c][b]=0;
    mmu_[0][0]=0x0180u*0x2000u; mmu_[0][1]=0x0180u*0x2000u; mmu_[0][7]=0x03ffu*0x2000u;
    mmu_[1][0]=0x0180u*0x2000u; mmu_[1][7]=0x03ffu*0x2000u;
    sub_released_=false;

    main_cpu_.setIRQ(false); main_cpu_.setFIRQ(false); main_cpu_.reset();
    // These are held in reset by CUS117 until the main CPU writes SUBRES.
    sub_cpu_.setIRQ(false); sub_cpu_.setFIRQ(false); sub_cpu_.reset();
    sound_cpu_.setIRQ(false); sound_cpu_.setFIRQ(false); sound_cpu_.reset();
    mcu_.setIRQ(false); mcu_.setInternalIRQ(false,0xfff4); mcu_.reset();

    video_.render(video_ram_, video_control_, sprite_ram_, pal_r_,pal_g_,pal_b_,c116_regs_,false);
}

void Emulator::setSubsystemRelease(bool released) {
    if (released == sub_released_) return;
    sub_released_ = released;
    if (released) {
        sub_cpu_.setIRQ(false); sub_cpu_.setFIRQ(false); sub_cpu_.reset();
        sound_cpu_.setIRQ(false); sound_cpu_.setFIRQ(false); sound_cpu_.reset();
        mcu_.setIRQ(false); mcu_.setInternalIRQ(false,0xfff4); mcu_.reset();
        resetMcuPeripherals();
        mcu_patch_data_=0;
        sub_cycle_credit_=sound_cycle_credit_=mcu_cycle_credit_=0;
    } else {
        sub_cpu_.setIRQ(false); sub_cpu_.setFIRQ(false);
        sound_cpu_.setIRQ(false); sound_cpu_.setFIRQ(false);
        mcu_.setIRQ(false);
    }
}

u8 Emulator::cpuRead(int cpu, u16 address) {
    const u32 va = mmu_[cpu & 1][address >> 13] | (address & 0x1fff);
    return virtualRead(va);
}

void Emulator::cpuWrite(int cpu, u16 address, u8 data) {
    if (address >= 0xe000) { c117RegisterWrite(cpu,address,data); return; }
    const u32 va = mmu_[cpu & 1][address >> 13] | (address & 0x1fff);
    virtualWrite(va,data);
}

void Emulator::c117RegisterWrite(int cpu, u16 address, u8 data) {
    const int reg=(address>>9)&0xf;
    if (reg <= 7) {
        u32& bank=mmu_[cpu&1][reg];
        if ((address&1)==0) bank=(bank&0x1fe000u)|((data&3u)*0x200000u);
        else bank=(bank&0x600000u)|(static_cast<u32>(data)*0x2000u);
        return;
    }
    switch(reg) {
        case 8: if(cpu==0) setSubsystemRelease((data&1)!=0); break; // F000 SUBRES
        case 9: kickWatchdog(cpu); break; // F200 CUS117 watchdog
        case 11: if(cpu==0) main_cpu_.setIRQ(false); else sub_cpu_.setIRQ(false); break;
        case 12: if(cpu==0) main_cpu_.setFIRQ(false); else sub_cpu_.setFIRQ(false); break;
        case 13: if(cpu==0) sub_cpu_.setFIRQ(true); break;
        case 14: if(cpu==0) mmu_[1][7]=0x600000u+static_cast<u32>(data)*0x2000u; break;
        default: break;
    }
}

u8 Emulator::virtualRead(u32 a) {
    if (a>=0x2e0000 && a<=0x2e7fff) return c116Read(static_cast<u16>(a-0x2e0000));
    if (a>=0x2f0000 && a<=0x2f7fff) return video_ram_[a-0x2f0000];
    if (a>=0x2f8000 && a<=0x2f9fff) return keyRead(static_cast<u16>(a-0x2f8000));
    if (a>=0x2fc000 && a<=0x2fc7ff) return scratch_ram_[a-0x2fc000];
    if (a>=0x2fc800 && a<=0x2fcfff) return sprite_ram_[a-0x2fc800];
    if (a>=0x2fd000 && a<=0x2fdfff) return video_control_[(a-0x2fd000)&0x1f];
    if (a>=0x2fe000 && a<=0x2fefff) {
        const int o=(a-0x2fe000)&0x3ff;
        if(o>=0x100 && o<0x140) return audio_.cus30RegisterRead(o,cus30_ram_[o]);
        return cus30_ram_[o];
    }
    if (a>=0x2ff000 && a<=0x2fffff) return tri_ram_[(a-0x2ff000)&0x7ff];
    if (a>=0x300000 && a<=0x307fff) return work_ram_[a-0x300000];
    if (a>=0x400000 && a<=0x7fffff) {
        const std::size_t o=static_cast<std::size_t>(a-0x400000);
        return o<rom_.mainrom.size()?rom_.mainrom[o]:0xff;
    }
    return 0xff;
}

void Emulator::virtualWrite(u32 a,u8 d) {
    if (a>=0x2e0000 && a<=0x2e7fff) { c116Write(static_cast<u16>(a-0x2e0000),d); return; }
    if (a>=0x2f0000 && a<=0x2f7fff) { video_ram_[a-0x2f0000]=d; return; }
    if (a>=0x2f8000 && a<=0x2f9fff) { keyWrite(static_cast<u16>(a-0x2f8000),d); return; }
    if (a>=0x2fc000 && a<=0x2fc7ff) { scratch_ram_[a-0x2fc000]=d; return; }
    if (a>=0x2fc800 && a<=0x2fcfff) {
        const int o=a-0x2fc800; sprite_ram_[o]=d; if(o==0x7f2) sprite_copy_pending_=true; return;
    }
    if (a>=0x2fd000 && a<=0x2fdfff) { video_control_[(a-0x2fd000)&0x1f]=d; return; }
    if (a>=0x2fe000 && a<=0x2fefff) { cus30_ram_[(a-0x2fe000)&0x3ff]=d; return; }
    if (a>=0x2ff000 && a<=0x2fffff) { tri_ram_[(a-0x2ff000)&0x7ff]=d; return; }
    if (a>=0x300000 && a<=0x307fff) { work_ram_[a-0x300000]=d; return; }
}

u8 Emulator::c116Read(u16 o) const {
    const int section=o&0x1800;
    if(section==0x1800) { int r=(o&0xf)>>1; return (o&1)?static_cast<u8>(c116_regs_[r]):static_cast<u8>(c116_regs_[r]>>8); }
    const int idx=((o&0x6000)>>2)|(o&0x7ff);
    if(section==0x0000) return pal_r_[idx];
    if(section==0x0800) return pal_g_[idx];
    return pal_b_[idx];
}
void Emulator::c116Write(u16 o,u8 d) {
    const int section=o&0x1800;
    if(section==0x1800) { int r=(o&0xf)>>1; if(o&1)c116_regs_[r]=(c116_regs_[r]&0xff00)|d; else c116_regs_[r]=(c116_regs_[r]&0x00ff)|(static_cast<u16>(d)<<8); return; }
    const int idx=((o&0x6000)>>2)|(o&0x7ff);
    if(section==0x0000) pal_r_[idx]=d; else if(section==0x0800) pal_g_[idx]=d; else pal_b_[idx]=d;
}

u8 Emulator::keyRead(u16 o) {
    key_numerator_high_=0;
    if(o<4) {
        if(o==0)return static_cast<u8>(key_remainder_>>8);
        if(o==1)return static_cast<u8>(key_remainder_);
        if(o==2)return static_cast<u8>(key_quotient_>>8);
        return static_cast<u8>(key_quotient_);
    }
    if(o==4)return 0x12; // CUS151 Pac-Mania key number
    return 0;
}
void Emulator::keyWrite(u16 o,u8 d) {
    if(o>=5) return;
    key_[o]=d;
    if(o==3) {
        const u32 den=(static_cast<u32>(key_[0])<<8)|key_[1];
        const u32 num=(key_numerator_high_<<16)|(static_cast<u32>(key_[2])<<8)|key_[3];
        if(den){key_quotient_=num/den;key_remainder_=num%den;}else{key_quotient_=0xffff;key_remainder_=0;}
        key_numerator_high_=(static_cast<u32>(key_[2])<<8)|key_[3];
    }
}

u8 Emulator::soundRead(u16 a) {
    if(a<0x4000) { const std::size_t o=static_cast<std::size_t>(sound_bank_)*0x4000u+a; return o<rom_.audiocpu.size()?rom_.audiocpu[o]:0xff; }
    if(a==0x4000 || a==0x4001) return static_cast<u8>(ym_status_ | (ym_busy_clock_units_>0 ? 0x80 : 0));
    if(a>=0x5000 && a<=0x5fff) {int o=(a-0x5000)&0x3ff;if(o>=0x100&&o<0x140)return audio_.cus30RegisterRead(o,cus30_ram_[o]);return cus30_ram_[o];}
    if(a>=0x7000 && a<=0x7fff) return tri_ram_[(a-0x7000)&0x7ff];
    if(a>=0x8000 && a<=0x9fff) return sound_ram_[a-0x8000];
    if(a>=0xc000) { std::size_t o=a-0xc000; return o<rom_.audiocpu.size()?rom_.audiocpu[o]:0xff; }
    return 0xff;
}
void Emulator::soundWrite(u16 a,u8 d) {
    if(a==0x4000){ym_address_=d;return;} if(a==0x4001){ymWriteData(d);return;}
    if(a>=0x5000&&a<=0x5fff){cus30_ram_[(a-0x5000)&0x3ff]=d;return;}
    if(a>=0x7000&&a<=0x7fff){tri_ram_[(a-0x7000)&0x7ff]=d;return;}
    if(a>=0x8000&&a<=0x9fff){sound_ram_[a-0x8000]=d;return;}
    if(a==0xc000||a==0xc001){sound_bank_=(d&0x70)>>4;return;}
    if(a==0xd001){kickWatchdog(2);return;}
    if(a==0xe000){sound_cpu_.setIRQ(false);return;}
}


void Emulator::updateYmIrq() {
    const bool irq = ((ym_status_ & 0x01) && (ym_control_ & 0x04)) ||
                     ((ym_status_ & 0x02) && (ym_control_ & 0x08));
    sound_cpu_.setFIRQ(sub_released_ && irq);
}

void Emulator::ymWriteData(u8 data) {
    ym_data_ = data;
    ym_regs_[ym_address_] = data;
    audio_.ymWrite(ym_address_,data);
    // YM2151 data writes hold BUSY for 64 input clocks. Store the remaining
    // interval in cross-multiplied YM-clock/sound-CPU units so status polling
    // is independent of the 192 kHz audio batching granularity.
    ym_busy_clock_units_ = static_cast<s64>(64) * PacmanTiming::CpuClockHz;
    if (ym_address_ != 0x14) return;

    const u8 old = ym_control_;
    ym_control_ = data;
    if (data & 0x10) ym_status_ &= static_cast<u8>(~0x01);
    if (data & 0x20) ym_status_ &= static_cast<u8>(~0x02);

    const bool runA = (data & 0x01) != 0;
    const bool runB = (data & 0x02) != 0;
    if (runA && !(old & 0x01)) { ym_timer_a_counter_ = 0; ym_timer_a_phase_ = 0; }
    if (runB && !(old & 0x02)) { ym_timer_b_counter_ = 0; ym_timer_b_phase_ = 0; }
    ym_timer_a_running_ = runA;
    ym_timer_b_running_ = runB;
    updateYmIrq();
}

void Emulator::tickYmTimers(int audioSamples) {
    // Timer A advances at chip_clock/64; Timer B at chip_clock/1024.
    // Keeping the remainder as an integer phase avoids long-term drift.
    const u64 clocks = static_cast<u64>(3579545) * static_cast<u64>(audioSamples);
    if (ym_timer_a_running_) {
        ym_timer_a_phase_ += clocks;
        const u64 denom = static_cast<u64>(192000) * 64u;
        while (ym_timer_a_phase_ >= denom) {
            ym_timer_a_phase_ -= denom;
            const int value = (static_cast<int>(ym_regs_[0x10]) << 2) | (ym_regs_[0x11] & 3);
            const int period = std::max(1, 1024 - value);
            if (++ym_timer_a_counter_ >= period) {
                ym_timer_a_counter_ = 0;
                ym_status_ |= 0x01;
                if(ym_control_ & 0x80) audio_.ymCsmTrigger();
            }
        }
    }
    if (ym_timer_b_running_) {
        ym_timer_b_phase_ += clocks;
        const u64 denom = static_cast<u64>(192000) * 1024u;
        while (ym_timer_b_phase_ >= denom) {
            ym_timer_b_phase_ -= denom;
            const int period = std::max(1, 256 - static_cast<int>(ym_regs_[0x12]));
            if (++ym_timer_b_counter_ >= period) {
                ym_timer_b_counter_ = 0;
                ym_status_ |= 0x02;
            }
        }
    }
    updateYmIrq();
}

u8 Emulator::playerPort(bool p2) const {
    const InputState& s=input_.state(); u8 v=0xff;
    if(!p2){if(s.p1_right)v&=~0x01;if(s.p1_left)v&=~0x02;if(s.p1_down)v&=~0x04;if(s.p1_up)v&=~0x08;if(s.p1_button1)v&=~0x10;if(s.start1)v&=~0x80;}
    else{if(s.p2_right)v&=~0x01;if(s.p2_left)v&=~0x02;if(s.p2_down)v&=~0x04;if(s.p2_up)v&=~0x08;if(s.p2_button1)v&=~0x10;if(s.start2)v&=~0x80;}
    return v;
}
u8 Emulator::coinPort() const {
    const InputState& s=input_.state(); u8 v=0xff;
    if(s.coin2) v&=~0x08;
    if(s.coin1) v&=~0x10;
    if(s.service1) v&=~0x20;
    if(s.service_test) v&=~0x40;
    return v;
}

u8 Emulator::mcuInternalRead(u8 a) {
    switch(a) {
        case 0x00: case 0x01: case 0x04: case 0x05: return 0xff; // DDR registers are write-only
        case 0x02: { const u8 ddr=mcu_internal_[0]; return static_cast<u8>((coinPort() & ~ddr) | (mcu_internal_[2] & ddr)); }
        case 0x03: { const u8 ddr=mcu_internal_[1]; return static_cast<u8>((0xffu & ~ddr) | (mcu_internal_[3] & ddr)); }
        // Ports 3/4 have no external System 1 callbacks, so undriven input bits
        // read high while DDR-selected output bits read back their data latches.
        case 0x06: { const u8 ddr=mcu_internal_[4]; return static_cast<u8>((0xffu & ~ddr) | (mcu_internal_[6] & ddr)); }
        case 0x07: { const u8 ddr=mcu_internal_[5]; return static_cast<u8>((0xffu & ~ddr) | (mcu_internal_[7] & ddr)); }
        case 0x08: mcu_pending_tcsr_=0; updateMcuInternalIrq(); return mcu_tcsr_;
        case 0x09: if((mcu_pending_tcsr_&0x20)==0)mcu_tcsr_&=static_cast<u8>(~0x20); updateMcuInternalIrq(); return static_cast<u8>(mcu_counter_>>8);
        case 0x0a: return static_cast<u8>(mcu_counter_);
        case 0x0b: return static_cast<u8>(mcu_output_compare_>>8);
        case 0x0c: return static_cast<u8>(mcu_output_compare_);
        case 0x0d: if((mcu_pending_tcsr_&0x80)==0)mcu_tcsr_&=static_cast<u8>(~0x80); updateMcuInternalIrq(); return static_cast<u8>(mcu_input_capture_>>8);
        case 0x0e: return static_cast<u8>(mcu_input_capture_);
        case 0x11: return static_cast<u8>(mcu_internal_[0x11] | 0x20); // SCI TDRE defaults high
        case 0x14: return static_cast<u8>(mcu_ram_ctrl_ | 0x3f);
        default: return (a>=0x80)?mcu_internal_[a]:0xff;
    }
}

void Emulator::mcuInternalWrite(u8 a,u8 d) {
    switch(a) {
        case 0x00: mcu_internal_[0]=d; return;
        case 0x01: mcu_internal_[1]=d; return;
        case 0x02: mcu_internal_[2]=d; return;
        case 0x03: mcu_internal_[3]=d; audio_.setDacGain(d); return;
        case 0x04: mcu_internal_[4]=d; return;
        case 0x05: mcu_internal_[5]=d; return;
        case 0x06: mcu_internal_[6]=d; return;
        case 0x07: mcu_internal_[7]=d; return;
        case 0x08:
            mcu_tcsr_=static_cast<u8>((mcu_tcsr_&0xe0)|(d&0x1f));
            mcu_pending_tcsr_&=mcu_tcsr_; updateMcuInternalIrq(); return;
        case 0x09: {
            // HD63701 CH write latches the high byte but forces the free-running
            // counter low word to $FFF8.  The 32-bit epoch is preserved.
            mcu_counter_latch_=d;
            mcu_counter_ext_=(mcu_counter_ext_&~0xffffULL)|0xfff8ULL;
            mcu_counter_=0xfff8;
            rescheduleMcuOverflow();
            rescheduleMcuCompare();
            return;
        }
        case 0x0a:
            mcu_counter_ext_=(mcu_counter_ext_&~0xffffULL)|static_cast<u64>((static_cast<u16>(mcu_counter_latch_)<<8)|d);
            mcu_counter_=static_cast<u16>(mcu_counter_ext_);
            rescheduleMcuOverflow();
            rescheduleMcuCompare();
            return;
        case 0x0b:
            if((mcu_pending_tcsr_&0x40)==0)mcu_tcsr_&=static_cast<u8>(~0x40);
            mcu_output_compare_=static_cast<u16>((static_cast<u16>(d)<<8)|(mcu_output_compare_&0xff));
            rescheduleMcuCompare(); updateMcuInternalIrq(); return;
        case 0x0c:
            if((mcu_pending_tcsr_&0x40)==0)mcu_tcsr_&=static_cast<u8>(~0x40);
            mcu_output_compare_=static_cast<u16>((mcu_output_compare_&0xff00)|d);
            rescheduleMcuCompare(); updateMcuInternalIrq(); return;
        case 0x10: mcu_internal_[a]=d; return; // SCI rate control (serial link unused on System 1)
        case 0x11: mcu_internal_[a]=static_cast<u8>((mcu_internal_[a]&0xe0)|(d&0x1f)); return;
        case 0x13: mcu_internal_[a]=d; mcu_internal_[0x11]&=static_cast<u8>(~0x20); return;
        case 0x14: mcu_ram_ctrl_=d; return;
        default: if(a>=0x80)mcu_internal_[a]=d; return;
    }
}

void Emulator::updateMcuInternalIrq() {
    if((mcu_tcsr_&0x40) && (mcu_tcsr_&0x08)) { mcu_.setInternalIRQ(true,0xfff4); return; }
    if((mcu_tcsr_&0x20) && (mcu_tcsr_&0x04)) { mcu_.setInternalIRQ(true,0xfff2); return; }
    mcu_.setInternalIRQ(false,0xfff4);
}

void Emulator::resetMcuPeripherals() {
    // Device-reset state from the HD63701/6801 timer block.  Keep this in the
    // board wrapper because the CPU core deliberately delegates on-chip I/O.
    mcu_tcsr_=0;
    mcu_pending_tcsr_=0;
    mcu_counter_latch_=0;
    mcu_ram_ctrl_=0x40;
    mcu_counter_=0;
    mcu_output_compare_=0xffff;
    mcu_input_capture_=0;
    mcu_counter_ext_=0;
    mcu_compare_next_ext_=0xffff;
    mcu_overflow_next_ext_=0xffff;
    mcu_internal_.fill(0);
    mcu_internal_[0x11]=0x20; // SCI TDRE high after reset
    updateMcuInternalIrq();
}

void Emulator::rescheduleMcuCompare() {
    // MAME's HD63701 core tracks a high-word epoch for the compare register.
    // A compare value already passed in the current 16-bit sweep belongs to
    // the next sweep; equality remains armed and fires on the next E cycle.
    const u64 base=mcu_counter_ext_&~0xffffULL;
    const u16 now=static_cast<u16>(mcu_counter_ext_);
    mcu_compare_next_ext_=base+static_cast<u64>(mcu_output_compare_);
    if(mcu_output_compare_<now)mcu_compare_next_ext_+=0x10000ULL;
}

void Emulator::rescheduleMcuOverflow() {
    // Timer overflow is generated when the free-running counter reaches FFFF.
    // Counter writes restart that event in the current high-word epoch.
    const u64 base=mcu_counter_ext_&~0xffffULL;
    mcu_overflow_next_ext_=base+0xffffULL;
}

void Emulator::tickMcuTimer(int cycles) {
    if(cycles<=0)return;
    const u64 old=mcu_counter_ext_;
    const u64 now=old+static_cast<u64>(cycles);

    // After a match the next output-compare event is one full 16-bit period
    // later.  This avoids the old modulo implementation's erroneous immediate
    // retrigger when CT == OCR.
    if(mcu_compare_next_ext_<=now) {
        mcu_tcsr_|=0x40;
        mcu_pending_tcsr_|=0x40;
        do { mcu_compare_next_ext_+=0x10000ULL; } while(mcu_compare_next_ext_<=now);
    }
    if(mcu_overflow_next_ext_<=now) {
        mcu_tcsr_|=0x20;
        mcu_pending_tcsr_|=0x20;
        do { mcu_overflow_next_ext_+=0x10000ULL; } while(mcu_overflow_next_ext_<=now);
    }

    mcu_counter_ext_=now;
    mcu_counter_=static_cast<u16>(now);
    updateMcuInternalIrq();
}

u8 Emulator::mcuRead(u16 a) {
    if(a<0x100) return mcuInternalRead(static_cast<u8>(a));
    if(a>=0x1000&&a<=0x1003) {
        // Namco System 1 feeds the single 8-bit DIP bank through a 74LS257.
        // ba_w(): low nibble=A, high nibble=B; address bit 1 selects B.
        const u8 dip=input_.readDSW1();
        const u8 nibble=(a&0x0002)?static_cast<u8>(dip>>4):static_cast<u8>(dip&0x0f);
        const u8 reversed=static_cast<u8>(((nibble&0x01)<<3)|((nibble&0x02)<<1)|((nibble&0x04)>>1)|((nibble&0x08)>>3));
        return static_cast<u8>(0xf0|reversed);
    }
    if(a==0x1400) return playerPort(false);
    if(a==0x1401) return playerPort(true);
    if(a>=0x4000&&a<=0xbfff){std::size_t o=static_cast<std::size_t>(mcu_bank_)*0x8000u+(a-0x4000);return o<rom_.voice.size()?rom_.voice[o]:0xff;}
    if(a>=0xc000&&a<=0xc7ff)return tri_ram_[a-0xc000];
    if(a>=0xc800&&a<=0xcfff)return nvram_[a-0xc800];
    if(a>=0xf000){std::size_t o=a-0xf000;return o<rom_.mcu.size()?rom_.mcu[o]:0xff;}
    return 0xff;
}
void Emulator::mcuWrite(u16 a,u8 d) {
    if(a<0x100){mcuInternalWrite(static_cast<u8>(a),d);return;}
    if(a>=0xc000&&a<=0xc7ff){
        const int o=a-0xc000;
        if(o==0){if(mcu_patch_data_!=0xa6){mcu_patch_data_=d;tri_ram_[0]=d;}}else tri_ram_[o]=d;
        return;
    }
    if(a>=0xc800&&a<=0xcfff){nvram_[a-0xc800]=d;return;}
    if(a==0xd000){audio_.setDac(0,d);return;}
    if(a==0xd400){audio_.setDac(1,d);return;}
    if(a==0xd800){
        int bank=0;u8 x=d;switch(x&0xfc){case 0xf8:bank=0;x^=2;break;case 0xf4:bank=4;break;case 0xec:bank=8;break;case 0xdc:bank=12;break;case 0xbc:bank=16;break;case 0x7c:bank=20;break;default:bank=0;break;}mcu_bank_=bank+(x&3);return;
    }
    if(a==0xf000){mcu_.setIRQ(false);return;}
}


void Emulator::kickWatchdog(int cpu) {
    if(cpu<0 || cpu>2)return;
    watchdog_mask_|=static_cast<u8>(1u<<cpu);
    // Match CUS117/MAME behavior: while sub CPUs are held reset, any main
    // watchdog access pets the timer. Once released, all three 6809s must
    // have checked in before the shared watchdog interval is renewed.
    if(!sub_released_ || watchdog_mask_==0x07){
        watchdog_mask_=0;
        watchdog_active_=true;
        watchdog_elapsed_master_clocks_=0;
    }
}

void Emulator::tickWatchdogFrame() {
    if(!watchdog_active_)return;
    watchdog_elapsed_master_clocks_ += static_cast<u64>(PacmanTiming::HorizontalTotal) * PacmanTiming::VerticalTotal * 8u;
    // MAME's unconfigured watchdog_timer default is three seconds. Use master
    // crystal clocks here to avoid host-time or floating-point drift.
    if(watchdog_elapsed_master_clocks_ >= static_cast<u64>(PacmanTiming::MasterClockHz) * 3u){
        reset();
    }
}

void Emulator::copySpritesIfRequested() {
    if(!sprite_copy_pending_)return;
    for(int i=0;i<0x800;i+=16)for(int j=10;j<16;j++)sprite_ram_[i+j]=sprite_ram_[i+j-6];
    sprite_copy_pending_=false;
}
void Emulator::run6809Budget(M6809& cpu,int budget,int& credit) {
    credit += budget;
    while(credit > 0) {
        int n=cpu.step();
        credit -= n>0?n:1;
    }
}
void Emulator::run6801Budget(M6801& cpu,int budget,int& credit) {
    credit += budget;
    while(credit > 0) {
        int n=cpu.step();
        if(n<1)n=1;
        tickMcuTimer(n);
        credit -= n;
    }
}

void Emulator::runFrame() {
    if(!rom_loaded_)return;
    // Eight scheduler slices per scanline provide tight CUS117 shared-bus
    // interleave while retaining substantial performance headroom.
    for(int line=0;line<PacmanTiming::VerticalTotal;line++) {
        if(line==16 && sub_released_) { sound_cpu_.setIRQ(true); mcu_.setIRQ(true); }
        if(line==240) { copySpritesIfRequested(); main_cpu_.setIRQ(true); if(sub_released_)sub_cpu_.setIRQ(true); }
        // Interleave the four processors every 12 E-cycles (eight slices per
        // scanline).  Four slices/scanline was just loose enough for the
        // boot-time CUS64/main/sub handshake to take the diagnostic ROM-test
        // path even with the service DIP off.  Eight slices is the first
        // stable point and also keeps live gameplay handshakes deterministic;
        // finer 16/32-slice tests produced identical framebuffers at the
        // validation checkpoints, so avoid their extra dispatch overhead.
        for(int q=0;q<4;q++) {
            for(int sub=0;sub<2;sub++) {
                const int cpuSlice=PacmanTiming::CpuCyclesPerScanline/8;
                const int mcuSlice=PacmanTiming::McuCyclesPerScanline/8;
                run6809Budget(main_cpu_,cpuSlice,main_cycle_credit_);
                if(sub_released_) {
                    run6809Budget(sub_cpu_,cpuSlice,sub_cycle_credit_);
                    const u64 soundBefore = sound_cpu_.totalCycles();
                    run6809Budget(sound_cpu_,cpuSlice,sound_cycle_credit_);
                    const u64 soundDelta = sound_cpu_.totalCycles() - soundBefore;
                    if (ym_busy_clock_units_ > 0) {
                        ym_busy_clock_units_ -= static_cast<s64>(soundDelta) * Ym2151Synth::ClockHz;
                        if (ym_busy_clock_units_ < 0) ym_busy_clock_units_ = 0;
                    }
                    run6801Budget(mcu_,mcuSlice,mcu_cycle_credit_);
                }
            }
            audio_.tickCus30(cus30_ram_,3); // 12*264 = 3168 samples/frame at 192 kHz
            tickYmTimers(3);
        }
    }
    const bool flip=(sprite_ram_[0x7f6]&1)!=0;
    video_.render(video_ram_,video_control_,sprite_ram_,pal_r_,pal_g_,pal_b_,c116_regs_,flip);
    ++frame_count_;
    tickWatchdogFrame();
}

} // namespace board_pacmania
