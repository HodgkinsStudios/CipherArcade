#include "MCS48.h"
#include <algorithm>

namespace board_mariobros {

MCS48::MCS48() : external_rom_(0) {
    internal_rom_.fill(0x00);
    // Public preservation bootstrap for the undumped M58715 internal ROM:
    // SEL MB1; JMP 0 -> external program at 0x800.
    internal_rom_[0] = 0xf5;
    internal_rom_[1] = 0x04;
    internal_rom_[2] = 0x00;
    reset();
}

void MCS48::reset() {
    ram_.fill(0);
    pc_ = prev_pc_ = 0;
    a_ = 0;
    psw_ = 0;
    f1_ = false;
    a11_ = 0;
    p1_ = 0xff;
    p2_ = 0xff;
    ea_ = false; // internal ROM selected at reset
    timer_ = prescaler_ = t1_history_ = 0;
    irq_state_ = irq_polled_ = irq_in_progress_ = false;
    timer_overflow_ = timer_flag_ = false;
    timer_irq_enabled_ = external_irq_enabled_ = false;
    timecount_enabled_ = 0;
    tune_latch_ = 0;
    p1_input_ = 0;
    t0_ = t1_ = false;
    dac_value_ = 0x80;
    cycle_budget_ = current_instruction_cycles_ = 0;
    instructions_executed_ = dac_writes_ = illegal_opcodes_ = 0;
}

u8& MCS48::reg(int index) {
    return ram_[((psw_ & B_FLAG) ? 24 : 0) + (index & 7)];
}
const u8& MCS48::reg(int index) const {
    return ram_[((psw_ & B_FLAG) ? 24 : 0) + (index & 7)];
}

u8 MCS48::programRead(u16 address) const {
    address &= 0x0fff;
    if (address < 0x0800 && !ea_) return internal_rom_[address];
    if (!external_rom_ || external_rom_->size() < 0x1000) return 0xff;
    return (*external_rom_)[address];
}

u8 MCS48::fetch() {
    const u8 value = programRead(pc_);
    pc_ = static_cast<u16>(((pc_ + 1) & 0x07ff) | (pc_ & 0x0800));
    return value;
}

u8 MCS48::ioRead(u8 address) const {
    // Mario's entire MCS-48 external-data/I/O page is tune_r(). P2 selects
    // either the Z80 tune latch (bit 7) or a 256-byte bank in the sound ROM.
    if (p2_ & 0x80) return tune_latch_;
    if (!external_rom_ || external_rom_->size() < 0x1000) return 0xff;
    return (*external_rom_)[((p2_ & 0x0f) << 8) | address];
}

void MCS48::ioWrite(u8, u8 value) {
    dac_value_ = value;
    ++dac_writes_;
}

u8 MCS48::portRead(int port) const {
    if (port == 1) return static_cast<u8>(p1_input_ & p1_);
    if (port == 2) return static_cast<u8>((p2_ & 0xef) & p2_); // P24 is tied to GND
    return 0xff;
}

void MCS48::portWrite(int port, u8 value) {
    if (port == 1) {
        p1_ = value;
    } else if (port == 2) {
        p2_ = value;
        // Mario wires P25 through an inverter to EA.
        ea_ = (value & 0x20) == 0;
    }
}

bool MCS48::testRead(int line) const { return line ? t1_ : t0_; }

void MCS48::burn(int cycles) {
    current_instruction_cycles_ += cycles;
    if (timecount_enabled_) {
        bool overflow = false;
        if (timecount_enabled_ & TIMER_ENABLED) {
            const u8 old = timer_;
            int p = static_cast<int>(prescaler_) + cycles;
            timer_ = static_cast<u8>(timer_ + (p >> 5));
            prescaler_ = static_cast<u8>(p & 0x1f);
            overflow = timer_ < old;
        } else if (timecount_enabled_ & COUNTER_ENABLED) {
            for (int i=0;i<cycles;++i) {
                t1_history_ = static_cast<u8>((t1_history_ << 1) | (testRead(1) ? 1 : 0));
                if ((t1_history_ & 3) == 2) {
                    const u8 old = timer_++;
                    if (old == 0xff) overflow = true;
                }
            }
        }
        if (overflow) {
            timer_flag_ = true;
            if (timer_irq_enabled_) timer_overflow_ = true;
        }
    }
}

void MCS48::add(u8 value, bool carry) {
    const unsigned cin = carry && (psw_ & C_FLAG) ? 1u : 0u;
    const unsigned sum = static_cast<unsigned>(a_) + value + cin;
    const unsigned low = static_cast<unsigned>(a_ & 0x0f) + (value & 0x0f) + cin;
    psw_ = static_cast<u8>(psw_ & ~(C_FLAG | A_FLAG));
    if (sum & 0x100) psw_ |= C_FLAG;
    if (low & 0x10) psw_ |= A_FLAG;
    a_ = static_cast<u8>(sum);
}

void MCS48::pushPcPsw() {
    const u8 sp = psw_ & 7;
    ramWrite(static_cast<u8>(8 + 2*sp), static_cast<u8>(pc_));
    ramWrite(static_cast<u8>(9 + 2*sp), static_cast<u8>(((pc_ >> 8) & 0x0f) | (psw_ & 0xf0)));
    psw_ = static_cast<u8>((psw_ & 0xf0) | ((sp + 1) & 7));
}

void MCS48::pullPc(bool restorePsw) {
    const u8 sp = static_cast<u8>((psw_ - 1) & 7);
    const u8 low = ramRead(static_cast<u8>(8 + 2*sp));
    const u8 high = ramRead(static_cast<u8>(9 + 2*sp));
    pc_ = static_cast<u16>(low | ((high & 0x0f) << 8));
    if (irq_in_progress_) pc_ &= 0x07ff;
    if (restorePsw) psw_ = static_cast<u8>((high & 0xf0) | sp);
    else psw_ = static_cast<u8>((psw_ & 0xf0) | sp);
}

void MCS48::jumpPage(u16 page) {
    const u8 dest = fetch();
    const u16 bank = irq_in_progress_ ? 0 : a11_;
    pc_ = static_cast<u16>(page | dest | bank);
}
void MCS48::callPage(u16 page) {
    const u8 dest = fetch();
    pushPcPsw();
    const u16 bank = irq_in_progress_ ? 0 : a11_;
    pc_ = static_cast<u16>(page | dest | bank);
}
void MCS48::jumpConditional(bool condition) {
    const u16 high = pc_ & 0x0f00;
    const u8 dest = fetch();
    if (condition) pc_ = static_cast<u16>(high | dest);
}

void MCS48::checkInterrupts() {
    if (irq_in_progress_) return;
    if (irq_state_ && external_irq_enabled_) {
        burn(2);
        irq_in_progress_ = true;
        if (irq_polled_) {
            pc_ = static_cast<u16>(((prev_pc_ + 1) & 0x07ff) | (prev_pc_ & 0x0800));
            jumpConditional(true);
        }
        pushPcPsw();
        pc_ = 0x0003;
    } else if (timer_overflow_ && timer_irq_enabled_) {
        burn(2);
        irq_in_progress_ = true;
        pushPcPsw();
        pc_ = 0x0007;
        timer_overflow_ = false;
    }
}

int MCS48::executeOne() {
    current_instruction_cycles_ = 0;
    prev_pc_ = pc_;
    irq_polled_ = false;
    checkInterrupts();
    const u8 op = fetch();
    ++instructions_executed_;

    // Dense register forms first.
    if ((op & 0xf8) == 0x18) { burn(1); ++reg(op & 7); return current_instruction_cycles_; }
    if ((op & 0xf8) == 0x28) { burn(1); u8& r=reg(op&7); std::swap(a_,r); return current_instruction_cycles_; }
    if ((op & 0xf8) == 0x48) { burn(1); a_|=reg(op&7); return current_instruction_cycles_; }
    if ((op & 0xf8) == 0x58) { burn(1); a_&=reg(op&7); return current_instruction_cycles_; }
    if ((op & 0xf8) == 0x68) { burn(1); add(reg(op&7),false); return current_instruction_cycles_; }
    if ((op & 0xf8) == 0x78) { burn(1); add(reg(op&7),true); return current_instruction_cycles_; }
    if ((op & 0xf8) == 0xa8) { burn(1); reg(op&7)=a_; return current_instruction_cycles_; }
    if ((op & 0xf8) == 0xb8) { burn(2); reg(op&7)=fetch(); return current_instruction_cycles_; }
    if ((op & 0xf8) == 0xc8) { burn(1); --reg(op&7); return current_instruction_cycles_; }
    if ((op & 0xf8) == 0xd8) { burn(1); a_^=reg(op&7); return current_instruction_cycles_; }
    if ((op & 0xf8) == 0xe8) { burn(2); u8& r=reg(op&7); --r; jumpConditional(r!=0); return current_instruction_cycles_; }
    if ((op & 0xf8) == 0xf8) { burn(1); a_=reg(op&7); return current_instruction_cycles_; }

    switch(op) {
        case 0x00: burn(1); break;
        case 0x02: burn(2); break; // OUTL BUS,A (unused on Mario)
        case 0x03: burn(2); add(fetch(),false); break;
        case 0x04: burn(2); jumpPage(0x000); break;
        case 0x05: burn(1); external_irq_enabled_=true; break;
        case 0x07: burn(1); --a_; break;
        case 0x08: burn(2); a_=0xff; break; // INS A,BUS
        case 0x09: burn(2); a_=portRead(1); break;
        case 0x0a: burn(2); a_=portRead(2); break;
        case 0x0c: case 0x0d: case 0x0e: case 0x0f: burn(2); a_=0x0f; break;
        case 0x10: burn(1); ramWrite(reg(0),static_cast<u8>(ramRead(reg(0))+1)); break;
        case 0x11: burn(1); ramWrite(reg(1),static_cast<u8>(ramRead(reg(1))+1)); break;
        case 0x12: burn(2); jumpConditional((a_&0x01)!=0); break;
        case 0x13: burn(2); add(fetch(),true); break;
        case 0x14: burn(2); callPage(0x000); break;
        case 0x15: burn(1); external_irq_enabled_=false; break;
        case 0x16: burn(2); jumpConditional(timer_flag_); timer_flag_=false; break;
        case 0x17: burn(1); ++a_; break;
        case 0x20: {burn(1);u8 m=ramRead(reg(0));ramWrite(reg(0),a_);a_=m;break;}
        case 0x21: {burn(1);u8 m=ramRead(reg(1));ramWrite(reg(1),a_);a_=m;break;}
        case 0x23: burn(2); a_=fetch(); break;
        case 0x24: burn(2); jumpPage(0x100); break;
        case 0x25: burn(1); timer_irq_enabled_=true; break;
        case 0x26: burn(2); jumpConditional(!testRead(0)); break;
        case 0x27: burn(1); a_=0; break;
        case 0x30: {burn(1);u8 m=ramRead(reg(0));ramWrite(reg(0),static_cast<u8>((m&0xf0)|(a_&0x0f)));a_=static_cast<u8>((a_&0xf0)|(m&0x0f));break;}
        case 0x31: {burn(1);u8 m=ramRead(reg(1));ramWrite(reg(1),static_cast<u8>((m&0xf0)|(a_&0x0f)));a_=static_cast<u8>((a_&0xf0)|(m&0x0f));break;}
        case 0x32: burn(2); jumpConditional((a_&0x02)!=0); break;
        case 0x34: burn(2); callPage(0x100); break;
        case 0x35: burn(1); timer_irq_enabled_=false; timer_overflow_=false; break;
        case 0x36: burn(2); jumpConditional(testRead(0)); break;
        case 0x37: burn(1); a_^=0xff; break;
        case 0x39: burn(2); portWrite(1,a_); break;
        case 0x3a: burn(2); portWrite(2,a_); break;
        case 0x3c: case 0x3d: case 0x3e: case 0x3f: burn(2); break;
        case 0x40: burn(1); a_|=ramRead(reg(0)); break;
        case 0x41: burn(1); a_|=ramRead(reg(1)); break;
        case 0x42: burn(1); a_=timer_; break;
        case 0x43: burn(2); a_|=fetch(); break;
        case 0x44: burn(2); jumpPage(0x200); break;
        case 0x45: burn(1); if(!(timecount_enabled_&COUNTER_ENABLED))t1_history_=testRead(1)?1:0; timecount_enabled_=COUNTER_ENABLED; break;
        case 0x46: burn(2); jumpConditional(!testRead(1)); break;
        case 0x47: burn(1); a_=static_cast<u8>((a_<<4)|(a_>>4)); break;
        case 0x50: burn(1); a_&=ramRead(reg(0)); break;
        case 0x51: burn(1); a_&=ramRead(reg(1)); break;
        case 0x52: burn(2); jumpConditional((a_&0x04)!=0); break;
        case 0x53: burn(2); a_&=fetch(); break;
        case 0x54: burn(2); callPage(0x200); break;
        case 0x55: burn(1); timecount_enabled_=TIMER_ENABLED; prescaler_=0; break;
        case 0x56: burn(2); jumpConditional(testRead(1)); break;
        case 0x57: {burn(1); if((a_&0x0f)>9||(psw_&A_FLAG)){if(a_>0xf9)psw_|=C_FLAG;a_=static_cast<u8>(a_+6);}if((a_&0xf0)>0x90||(psw_&C_FLAG)){a_=static_cast<u8>(a_+0x60);psw_|=C_FLAG;}break;}
        case 0x60: burn(1); add(ramRead(reg(0)),false); break;
        case 0x61: burn(1); add(ramRead(reg(1)),false); break;
        case 0x62: burn(1); timer_=a_; break;
        case 0x64: burn(2); jumpPage(0x300); break;
        case 0x65: burn(1); timecount_enabled_=0; break;
        case 0x67: {burn(1);u8 c=static_cast<u8>((a_&1)?C_FLAG:0);a_=static_cast<u8>((a_>>1)|(psw_&C_FLAG));psw_=static_cast<u8>((psw_&~C_FLAG)|c);break;}
        case 0x70: burn(1); add(ramRead(reg(0)),true); break;
        case 0x71: burn(1); add(ramRead(reg(1)),true); break;
        case 0x72: burn(2); jumpConditional((a_&0x08)!=0); break;
        case 0x74: burn(2); callPage(0x300); break;
        case 0x75: burn(1); break; // ENT0 CLK, no external T0 clock consumer here
        case 0x76: burn(2); jumpConditional(f1_); break;
        case 0x77: burn(1); a_=static_cast<u8>((a_>>1)|(a_<<7)); break;
        case 0x80: burn(2); a_=ioRead(reg(0)); break;
        case 0x81: burn(2); a_=ioRead(reg(1)); break;
        case 0x83: burn(2); pullPc(false); break;
        case 0x84: burn(2); jumpPage(0x400); break;
        case 0x85: burn(1); psw_&=static_cast<u8>(~F_FLAG); break;
        case 0x86: burn(2); irq_polled_=!irq_state_; jumpConditional(irq_state_); break;
        case 0x88: burn(2); (void)fetch(); break;
        case 0x89: burn(2); p1_|=fetch(); portWrite(1,p1_); break;
        case 0x8a: burn(2); p2_|=fetch(); portWrite(2,p2_); break;
        case 0x8c: case 0x8d: case 0x8e: case 0x8f: burn(2); break;
        case 0x90: burn(2); ioWrite(reg(0),a_); break;
        case 0x91: burn(2); ioWrite(reg(1),a_); break;
        case 0x92: burn(2); jumpConditional((a_&0x10)!=0); break;
        case 0x93: burn(2); irq_in_progress_=false; pullPc(true); break;
        case 0x94: burn(2); callPage(0x400); break;
        case 0x95: burn(1); psw_^=F_FLAG; break;
        case 0x96: burn(2); jumpConditional(a_!=0); break;
        case 0x97: burn(1); psw_&=static_cast<u8>(~C_FLAG); break;
        case 0x98: burn(2); (void)fetch(); break;
        case 0x99: burn(2); p1_&=fetch(); portWrite(1,p1_); break;
        case 0x9a: burn(2); p2_&=fetch(); portWrite(2,p2_); break;
        case 0x9c: case 0x9d: case 0x9e: case 0x9f: burn(2); break;
        case 0xa0: burn(1); ramWrite(reg(0),a_); break;
        case 0xa1: burn(1); ramWrite(reg(1),a_); break;
        case 0xa3: burn(2); a_=programRead(static_cast<u16>((pc_&0x0f00)|a_)); break;
        case 0xa4: burn(2); jumpPage(0x500); break;
        case 0xa5: burn(1); f1_=false; break;
        case 0xa7: burn(1); psw_^=C_FLAG; break;
        case 0xb0: burn(2); ramWrite(reg(0),fetch()); break;
        case 0xb1: burn(2); ramWrite(reg(1),fetch()); break;
        case 0xb2: burn(2); jumpConditional((a_&0x20)!=0); break;
        case 0xb3: burn(2); pc_=static_cast<u16>((pc_&0x0f00)|programRead(static_cast<u16>((pc_&0x0f00)|a_))); break;
        case 0xb4: burn(2); callPage(0x500); break;
        case 0xb5: burn(1); f1_=!f1_; break;
        case 0xb6: burn(2); jumpConditional((psw_&F_FLAG)!=0); break;
        case 0xc4: burn(2); jumpPage(0x600); break;
        case 0xc5: burn(1); psw_&=static_cast<u8>(~B_FLAG); break;
        case 0xc6: burn(2); jumpConditional(a_==0); break;
        case 0xc7: burn(1); a_=static_cast<u8>(psw_|0x08); break;
        case 0xd0: burn(1); a_^=ramRead(reg(0)); break;
        case 0xd1: burn(1); a_^=ramRead(reg(1)); break;
        case 0xd2: burn(2); jumpConditional((a_&0x40)!=0); break;
        case 0xd3: burn(2); a_^=fetch(); break;
        case 0xd4: burn(2); callPage(0x600); break;
        case 0xd5: burn(1); psw_|=B_FLAG; break;
        case 0xd7: burn(1); psw_=static_cast<u8>(a_&~0x08); break;
        case 0xe3: burn(2); a_=programRead(static_cast<u16>(0x300|a_)); break;
        case 0xe4: burn(2); jumpPage(0x700); break;
        case 0xe5: burn(1); a11_=0x000; break;
        case 0xe6: burn(2); jumpConditional((psw_&C_FLAG)==0); break;
        case 0xe7: burn(1); a_=static_cast<u8>((a_<<1)|(a_>>7)); break;
        case 0xf0: burn(1); a_=ramRead(reg(0)); break;
        case 0xf1: burn(1); a_=ramRead(reg(1)); break;
        case 0xf2: burn(2); jumpConditional((a_&0x80)!=0); break;
        case 0xf4: burn(2); callPage(0x700); break;
        case 0xf5: burn(1); a11_=0x800; break;
        case 0xf6: burn(2); jumpConditional((psw_&C_FLAG)!=0); break;
        case 0xf7: {burn(1);u8 c=static_cast<u8>(a_&C_FLAG);a_=static_cast<u8>((a_<<1)|(psw_>>7));psw_=static_cast<u8>((psw_&~C_FLAG)|c);break;}
        default: burn(1); ++illegal_opcodes_; break;
    }
    return current_instruction_cycles_;
}

void MCS48::runCycles(int cycles) {
    if (cycles <= 0) return;
    cycle_budget_ += cycles;
    while (cycle_budget_ > 0) {
        const int used = std::max(1, executeOne());
        cycle_budget_ -= used;
    }
}

} // namespace board_mariobros
