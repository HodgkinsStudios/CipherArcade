#include "MCS48.h"
#include <algorithm>

namespace board_donkeykong {

MCS48::MCS48() : bus_(0) { ram_.fill(0); reset(); }

void MCS48::powerOnReset() {
    ram_.fill(0);
    reset();
}

void MCS48::reset() {
    pc_=0; a11_=0; a_=0; psw_=0; f1_=false;
    p1_=0xff; p2_=0xff; bus_latch_=0xff;
    timer_=0; prescaler_=0; timer_flag_=false; timer_overflow_=false;
    timer_irq_enabled_=false; external_irq_enabled_=false;
    irq_line_=false; irq_in_progress_=false; time_mode_=TIME_STOPPED;
    t1_history_=false; expander_.fill(0x0f); total_cycles_=0;
    opcode_counts_.fill(0); external_interrupts_=0; timer_interrupts_=0;
    if (bus_) { bus_->portWrite(1,p1_); bus_->portWrite(2,p2_); bus_->busWrite(bus_latch_); }
}

u8 MCS48::fetch() {
    const u16 address=pc_ & 0x0fff;
    pc_=static_cast<u16>(((pc_+1)&0x07ff)|(pc_&0x0800));
    return bus_ ? bus_->programRead(address) : 0xff;
}
u8 MCS48::argument() { return fetch(); }

u8& MCS48::reg(int n) {
    const unsigned base=(psw_&B_FLAG)?24u:0u;
    return ram_[base+static_cast<unsigned>(n&7)];
}

u8 MCS48::readP1() { return bus_ ? static_cast<u8>(bus_->portRead(1,p1_)&p1_) : p1_; }
u8 MCS48::readP2() { return bus_ ? static_cast<u8>(bus_->portRead(2,p2_)&p2_) : p2_; }
void MCS48::writeP1(u8 v) { p1_=v; if(bus_) bus_->portWrite(1,v); }
void MCS48::writeP2(u8 v) { p2_=v; if(bus_) bus_->portWrite(2,v); }

void MCS48::pushPcPsw() {
    const u8 sp=psw_&7;
    ramWrite(static_cast<u8>(8+2*sp),static_cast<u8>(pc_));
    ramWrite(static_cast<u8>(9+2*sp),static_cast<u8>(((pc_>>8)&0x0f)|(psw_&0xf0)));
    psw_=static_cast<u8>((psw_&0xf0)|((sp+1)&7));
}
void MCS48::pullPc(bool restorePsw) {
    const u8 sp=static_cast<u8>((psw_-1)&7);
    const u8 lo=ramRead(static_cast<u8>(8+2*sp));
    const u8 hi=ramRead(static_cast<u8>(9+2*sp));
    pc_=static_cast<u16>(lo|((hi&0x0f)<<8));
    if (irq_in_progress_) pc_&=0x07ff;
    if (restorePsw) psw_=static_cast<u8>((hi&0xf0)|sp);
    else psw_=static_cast<u8>((psw_&0xf0)|sp);
}

void MCS48::add(u8 value,bool withCarry) {
    const unsigned ci=(withCarry && (psw_&C_FLAG))?1u:0u;
    const unsigned sum=static_cast<unsigned>(a_)+value+ci;
    const unsigned lo=static_cast<unsigned>(a_&0x0f)+(value&0x0f)+ci;
    psw_&=static_cast<u8>(~(C_FLAG|A_FLAG));
    if (sum&0x100) psw_|=C_FLAG;
    if (lo&0x10) psw_|=A_FLAG;
    a_=static_cast<u8>(sum);
}

void MCS48::jumpPage(bool condition) {
    const u16 page=pc_&0x0f00;
    const u8 target=argument();
    if(condition) pc_=static_cast<u16>(page|target);
}
void MCS48::absoluteJump(unsigned page,bool call) {
    const u8 low=argument();
    if(call) pushPcPsw();
    const u16 high=irq_in_progress_?0:a11_;
    pc_=static_cast<u16>((page<<8)|low|high);
}

void MCS48::timerTick(int cycles) {
    if(time_mode_==TIMER_ENABLED) {
        const u8 old=timer_;
        prescaler_+=static_cast<unsigned>(cycles);
        timer_=static_cast<u8>(timer_+(prescaler_>>5));
        prescaler_&=31u;
        if(timer_<old) {
            timer_flag_=true;
            if(timer_irq_enabled_) timer_overflow_=true;
        }
    } else if(time_mode_==COUNTER_ENABLED && bus_) {
        for(int i=0;i<cycles;++i) {
            const bool now=bus_->testRead(1);
            if(t1_history_ && !now) {
                ++timer_;
                if(timer_==0) { timer_flag_=true; if(timer_irq_enabled_) timer_overflow_=true; }
            }
            t1_history_=now;
        }
    }
}
void MCS48::burn(int cycles) { timerTick(cycles); total_cycles_+=static_cast<u64>(cycles); }

int MCS48::serviceInterruptIfNeeded() {
    if(irq_in_progress_) return 0;
    if(irq_line_ && external_irq_enabled_) {
        burn(2); irq_in_progress_=true; pushPcPsw(); pc_=0x003; ++external_interrupts_; return 2;
    }
    if(timer_overflow_ && timer_irq_enabled_) {
        burn(2); irq_in_progress_=true; pushPcPsw(); pc_=0x007; timer_overflow_=false; ++timer_interrupts_; return 2;
    }
    return 0;
}

void MCS48::expanderRead(int port) { a_=static_cast<u8>((a_&0xf0)|(expander_[port&3]&0x0f)); }
void MCS48::expanderWrite(int port,bool useAnd,bool useOr) {
    u8& p=expander_[port&3]; const u8 n=a_&0x0f;
    if(useAnd) p&=n; else if(useOr) p|=n; else p=n;
}

int MCS48::step() {
    if(!bus_) { burn(1); return 1; }
    const int irqCycles=serviceInterruptIfNeeded();
    if(irqCycles) return irqCycles;

    const u8 op=fetch();
    ++opcode_counts_[op];
    int cyc=1;
    bool cyclesBurned=false;

    // Most instructions have no timer-visible side effect, so their machine
    // cycles can be accounted after the operation. Timer-control/read/poll
    // opcodes below explicitly burn first, matching the MCS-48 execution
    // ordering used by the hardware/reference core.

    // Dense register-family instructions first.
    if((op&0xf8)==0x18) { ++reg(op&7); }
    else if((op&0xf8)==0x28) { std::swap(a_,reg(op&7)); }
    else if((op&0xf8)==0x48) { a_|=reg(op&7); }
    else if((op&0xf8)==0x58) { a_&=reg(op&7); }
    else if((op&0xf8)==0x68) { add(reg(op&7),false); }
    else if((op&0xf8)==0x78) { add(reg(op&7),true); }
    else if((op&0xf8)==0xa8) { reg(op&7)=a_; }
    else if((op&0xf8)==0xb8) { reg(op&7)=argument(); cyc=2; }
    else if((op&0xf8)==0xc8) { --reg(op&7); }
    else if((op&0xf8)==0xd8) { a_^=reg(op&7); }
    else if((op&0xf8)==0xe8) { --reg(op&7); jumpPage(reg(op&7)!=0); cyc=2; }
    else if((op&0xf8)==0xf8) { a_=reg(op&7); }
    else switch(op) {
        case 0x00: break; // NOP
        case 0x02: bus_latch_=a_; bus_->busWrite(a_); cyc=2; break;
        case 0x03: add(argument(),false); cyc=2; break;
        case 0x04: absoluteJump(0,false); cyc=2; break;
        case 0x05: external_irq_enabled_=true; break;
        case 0x07: --a_; break;
        case 0x08: a_=bus_->busRead(); cyc=2; break;
        case 0x09: a_=readP1(); cyc=2; break;
        case 0x0a: a_=readP2(); cyc=2; break;
        case 0x0c: expanderRead(0); cyc=2; break;
        case 0x0d: expanderRead(1); cyc=2; break;
        case 0x0e: expanderRead(2); cyc=2; break;
        case 0x0f: expanderRead(3); cyc=2; break;

        case 0x10: ramWrite(reg(0),static_cast<u8>(ramRead(reg(0))+1)); break;
        case 0x11: ramWrite(reg(1),static_cast<u8>(ramRead(reg(1))+1)); break;
        case 0x12: jumpPage((a_&0x01)!=0); cyc=2; break;
        case 0x13: add(argument(),true); cyc=2; break;
        case 0x14: absoluteJump(0,true); cyc=2; break;
        case 0x15: external_irq_enabled_=false; break;
        case 0x16: { cyc=2; burn(cyc); cyclesBurned=true; bool f=timer_flag_; timer_flag_=false; jumpPage(f); break; }
        case 0x17: ++a_; break;

        case 0x20: { u8 t=ramRead(reg(0)); ramWrite(reg(0),a_); a_=t; break; }
        case 0x21: { u8 t=ramRead(reg(1)); ramWrite(reg(1),a_); a_=t; break; }
        case 0x23: a_=argument(); cyc=2; break;
        case 0x24: absoluteJump(1,false); cyc=2; break;
        case 0x25: burn(1); cyclesBurned=true; timer_irq_enabled_=true; break;
        case 0x26: jumpPage(!bus_->testRead(0)); cyc=2; break;
        case 0x27: a_=0; break;

        case 0x30: { u8 r=ramRead(reg(0)); ramWrite(reg(0),static_cast<u8>((r&0xf0)|(a_&0x0f))); a_=static_cast<u8>((a_&0xf0)|(r&0x0f)); break; }
        case 0x31: { u8 r=ramRead(reg(1)); ramWrite(reg(1),static_cast<u8>((r&0xf0)|(a_&0x0f))); a_=static_cast<u8>((a_&0xf0)|(r&0x0f)); break; }
        case 0x32: jumpPage((a_&0x02)!=0); cyc=2; break;
        case 0x34: absoluteJump(1,true); cyc=2; break;
        case 0x35: burn(1); cyclesBurned=true; timer_irq_enabled_=false; timer_overflow_=false; break;
        case 0x36: jumpPage(bus_->testRead(0)); cyc=2; break;
        case 0x37: a_^=0xff; break;
        case 0x39: writeP1(a_); cyc=2; break;
        case 0x3a: writeP2(a_); cyc=2; break;
        case 0x3c: expanderWrite(0,false,false); cyc=2; break;
        case 0x3d: expanderWrite(1,false,false); cyc=2; break;
        case 0x3e: expanderWrite(2,false,false); cyc=2; break;
        case 0x3f: expanderWrite(3,false,false); cyc=2; break;

        case 0x40: a_|=ramRead(reg(0)); break;
        case 0x41: a_|=ramRead(reg(1)); break;
        case 0x42: burn(1); cyclesBurned=true; a_=timer_; break;
        case 0x43: a_|=argument(); cyc=2; break;
        case 0x44: absoluteJump(2,false); cyc=2; break;
        case 0x45: burn(1); cyclesBurned=true; if(time_mode_!=COUNTER_ENABLED) t1_history_=bus_->testRead(1); time_mode_=COUNTER_ENABLED; break;
        case 0x46: jumpPage(!bus_->testRead(1)); cyc=2; break;
        case 0x47: a_=static_cast<u8>((a_<<4)|(a_>>4)); break;

        case 0x50: a_&=ramRead(reg(0)); break;
        case 0x51: a_&=ramRead(reg(1)); break;
        case 0x52: jumpPage((a_&0x04)!=0); cyc=2; break;
        case 0x53: a_&=argument(); cyc=2; break;
        case 0x54: absoluteJump(2,true); cyc=2; break;
        case 0x55: burn(1); cyclesBurned=true; time_mode_=TIMER_ENABLED; prescaler_=0; break;
        case 0x56: jumpPage(bus_->testRead(1)); cyc=2; break;
        case 0x57:
            if((a_&0x0f)>9 || (psw_&A_FLAG)) { if(a_>0xf9) psw_|=C_FLAG; a_=static_cast<u8>(a_+6); }
            if((a_&0xf0)>0x90 || (psw_&C_FLAG)) { a_=static_cast<u8>(a_+0x60); psw_|=C_FLAG; }
            break;

        case 0x60: add(ramRead(reg(0)),false); break;
        case 0x61: add(ramRead(reg(1)),false); break;
        case 0x62: burn(1); cyclesBurned=true; timer_=a_; break;
        case 0x64: absoluteJump(3,false); cyc=2; break;
        case 0x65: burn(1); cyclesBurned=true; time_mode_=TIME_STOPPED; break;
        case 0x67: { u8 nc=static_cast<u8>((a_&1)?C_FLAG:0); a_=static_cast<u8>((a_>>1)|(psw_&C_FLAG)); psw_=static_cast<u8>((psw_&~C_FLAG)|nc); break; }

        case 0x70: add(ramRead(reg(0)),true); break;
        case 0x71: add(ramRead(reg(1)),true); break;
        case 0x72: jumpPage((a_&0x08)!=0); cyc=2; break;
        case 0x74: absoluteJump(3,true); cyc=2; break;
        case 0x75: break; // ENT0 CLK: not used by DK board
        case 0x76: jumpPage(f1_); cyc=2; break;
        case 0x77: a_=static_cast<u8>((a_>>1)|(a_<<7)); break;

        case 0x80: a_=bus_->externalRead(reg(0)); cyc=2; break;
        case 0x81: a_=bus_->externalRead(reg(1)); cyc=2; break;
        case 0x83: pullPc(false); cyc=2; break;
        case 0x84: absoluteJump(4,false); cyc=2; break;
        case 0x85: psw_&=static_cast<u8>(~F0_FLAG); break;
        case 0x86: jumpPage(irq_line_); cyc=2; break;
        case 0x88: bus_latch_=static_cast<u8>(bus_->busRead()|argument()); bus_->busWrite(bus_latch_); cyc=2; break;
        case 0x89: writeP1(static_cast<u8>(p1_|argument())); cyc=2; break;
        case 0x8a: writeP2(static_cast<u8>(p2_|argument())); cyc=2; break;
        case 0x8c: expanderWrite(0,false,true); cyc=2; break;
        case 0x8d: expanderWrite(1,false,true); cyc=2; break;
        case 0x8e: expanderWrite(2,false,true); cyc=2; break;
        case 0x8f: expanderWrite(3,false,true); cyc=2; break;

        case 0x90: bus_->externalWrite(reg(0),a_); cyc=2; break;
        case 0x91: bus_->externalWrite(reg(1),a_); cyc=2; break;
        case 0x92: jumpPage((a_&0x10)!=0); cyc=2; break;
        case 0x93: irq_in_progress_=false; pullPc(true); cyc=2; break;
        case 0x94: absoluteJump(4,true); cyc=2; break;
        case 0x95: psw_^=F0_FLAG; break;
        case 0x96: jumpPage(a_!=0); cyc=2; break;
        case 0x97: psw_&=static_cast<u8>(~C_FLAG); break;
        case 0x98: bus_latch_=static_cast<u8>(bus_->busRead()&argument()); bus_->busWrite(bus_latch_); cyc=2; break;
        case 0x99: writeP1(static_cast<u8>(p1_&argument())); cyc=2; break;
        case 0x9a: writeP2(static_cast<u8>(p2_&argument())); cyc=2; break;
        case 0x9c: expanderWrite(0,true,false); cyc=2; break;
        case 0x9d: expanderWrite(1,true,false); cyc=2; break;
        case 0x9e: expanderWrite(2,true,false); cyc=2; break;
        case 0x9f: expanderWrite(3,true,false); cyc=2; break;

        case 0xa0: ramWrite(reg(0),a_); break;
        case 0xa1: ramWrite(reg(1),a_); break;
        case 0xa3: a_=bus_->programRead(static_cast<u16>((pc_&0xf00)|a_)); cyc=2; break;
        case 0xa4: absoluteJump(5,false); cyc=2; break;
        case 0xa5: f1_=false; break;
        case 0xa7: psw_^=C_FLAG; break;

        case 0xb0: ramWrite(reg(0),argument()); cyc=2; break;
        case 0xb1: ramWrite(reg(1),argument()); cyc=2; break;
        case 0xb2: jumpPage((a_&0x20)!=0); cyc=2; break;
        case 0xb3: { const u16 page=pc_&0xf00; pc_=static_cast<u16>(page|bus_->programRead(static_cast<u16>(page|a_))); cyc=2; break; }
        case 0xb4: absoluteJump(5,true); cyc=2; break;
        case 0xb5: f1_=!f1_; break;
        case 0xb6: jumpPage((psw_&F0_FLAG)!=0); cyc=2; break;

        case 0xc4: absoluteJump(6,false); cyc=2; break;
        case 0xc5: psw_&=static_cast<u8>(~B_FLAG); break;
        case 0xc6: jumpPage(a_==0); cyc=2; break;
        case 0xc7: a_=static_cast<u8>(psw_|0x08); break;

        case 0xd0: a_^=ramRead(reg(0)); break;
        case 0xd1: a_^=ramRead(reg(1)); break;
        case 0xd2: jumpPage((a_&0x40)!=0); cyc=2; break;
        case 0xd3: a_^=argument(); cyc=2; break;
        case 0xd4: absoluteJump(6,true); cyc=2; break;
        case 0xd5: psw_|=B_FLAG; break;
        case 0xd7: psw_=static_cast<u8>(a_&~0x08); break;

        case 0xe3: a_=bus_->programRead(static_cast<u16>(0x300|a_)); cyc=2; break;
        case 0xe4: absoluteJump(7,false); cyc=2; break;
        case 0xe5: a11_=0; break;
        case 0xe6: jumpPage((psw_&C_FLAG)==0); cyc=2; break;
        case 0xe7: a_=static_cast<u8>((a_<<1)|(a_>>7)); break;

        case 0xf0: a_=ramRead(reg(0)); break;
        case 0xf1: a_=ramRead(reg(1)); break;
        case 0xf2: jumpPage((a_&0x80)!=0); cyc=2; break;
        case 0xf4: absoluteJump(7,true); cyc=2; break;
        case 0xf5: a11_=0x800; break;
        case 0xf6: jumpPage((psw_&C_FLAG)!=0); cyc=2; break;
        case 0xf7: { u8 nc=a_&C_FLAG; a_=static_cast<u8>((a_<<1)|(psw_>>7)); psw_=static_cast<u8>((psw_&~C_FLAG)|nc); break; }
        default: break; // Undefined/illegal opcodes consume one cycle.
    }

    if(!cyclesBurned) burn(cyc);
    return cyc;
}

int MCS48::runCycles(int cycles) {
    int used=0;
    while(used<cycles) used+=step();
    return used;
}

} // namespace board_donkeykong
