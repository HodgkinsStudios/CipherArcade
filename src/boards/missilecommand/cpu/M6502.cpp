#include "M6502.h"

namespace board_missilecommand {

M6502::M6502() : bus_(0), pc_(0), a_(0), x_(0), y_(0), s_(0xfd), p_(U|I), cycles_(0), irq_sample_i_(true) {}

u8 M6502::rd(u16 a, bool sync) {
    u8 v = bus_ ? bus_->read6502(a, sync) : 0xff;
    if (bus_) bus_->tick6502Cycle();
    ++cycles_;
    if (bus_) { int w=bus_->consumeWaitStates(); while(w-->0) { bus_->tick6502Cycle(); ++cycles_; } }
    return v;
}
void M6502::wr(u16 a, u8 v) {
    if (bus_) bus_->write6502(a, v);
    if (bus_) bus_->tick6502Cycle();
    ++cycles_;
    if (bus_) { int w=bus_->consumeWaitStates(); while(w-->0) { bus_->tick6502Cycle(); ++cycles_; } }
}
void M6502::idle(u16 a) { (void)rd(a, false); }
u8 M6502::fetch() { return rd(pc_++); }
u16 M6502::fetch16() { u8 lo=fetch(), hi=fetch(); return static_cast<u16>(lo | (hi<<8)); }
void M6502::push(u8 v) { wr(static_cast<u16>(0x0100 | s_), v); --s_; }
u8 M6502::pull() { ++s_; return rd(static_cast<u16>(0x0100 | s_)); }
void M6502::setNZ(u8 v) { setFlag(Z, v==0); setFlag(N, (v&0x80)!=0); }

void M6502::reset() {
    a_=x_=y_=0; s_=0xfd; p_=U|I; cycles_=0; irq_sample_i_=true;
    if (!bus_) { pc_=0; return; }
    // Seven-cycle NMOS reset sequence, with vector at FFFC/FFFD.
    rd(pc_); rd(pc_); rd(static_cast<u16>(0x0100|s_)); --s_;
    rd(static_cast<u16>(0x0100|s_)); --s_;
    rd(static_cast<u16>(0x0100|s_)); --s_;
    u8 lo=rd(0xfffc), hi=rd(0xfffd);
    pc_=static_cast<u16>(lo | (hi<<8));
    s_=0xfd; // externally visible conventional post-reset value
}

u16 M6502::zp() { return fetch(); }
u16 M6502::zpx(bool) { u8 b=fetch(); idle(b); return static_cast<u8>(b+x_); }
u16 M6502::zpy(bool) { u8 b=fetch(); idle(b); return static_cast<u8>(b+y_); }
u16 M6502::abs() { return fetch16(); }
u16 M6502::absx(bool write) {
    u8 lo=fetch(), hi=fetch(); u16 base=static_cast<u16>(lo|(hi<<8)); u16 a=static_cast<u16>(base+x_);
    if (write || ((base^a)&0xff00)) idle(static_cast<u16>((base&0xff00)|(a&0x00ff)));
    return a;
}
u16 M6502::absy(bool write) {
    u8 lo=fetch(), hi=fetch(); u16 base=static_cast<u16>(lo|(hi<<8)); u16 a=static_cast<u16>(base+y_);
    if (write || ((base^a)&0xff00)) idle(static_cast<u16>((base&0xff00)|(a&0x00ff)));
    return a;
}
u16 M6502::indx() {
    u8 z=fetch(); idle(z); z=static_cast<u8>(z+x_); u8 lo=rd(z); u8 hi=rd(static_cast<u8>(z+1)); return static_cast<u16>(lo|(hi<<8));
}
u16 M6502::indy(bool write) {
    u8 z=fetch(); u8 lo=rd(z); u8 hi=rd(static_cast<u8>(z+1)); u16 base=static_cast<u16>(lo|(hi<<8)); u16 a=static_cast<u16>(base+y_);
    if (write || ((base^a)&0xff00)) idle(static_cast<u16>((base&0xff00)|(a&0xff)));
    return a;
}

void M6502::compare(u8 r,u8 v) { u16 d=static_cast<u16>(r)-v; setFlag(C,r>=v); setNZ(static_cast<u8>(d)); }

void M6502::adc(u8 v) {
    const int cin=flag(C)?1:0;
    const u16 bin=static_cast<u16>(a_)+v+cin;
    setFlag(V, ((~(a_^v) & (a_^static_cast<u8>(bin))) & 0x80)!=0);
    if (!flag(D)) {
        setFlag(C, bin>0xff); a_=static_cast<u8>(bin); setNZ(a_); return;
    }
    // NMOS 6502 decimal mode: N/Z/V are based on binary ALU result; C on BCD result.
    const u8 binaryResult=static_cast<u8>(bin);
    setNZ(binaryResult);
    int lo=(a_&0x0f)+(v&0x0f)+cin;
    int hi=(a_>>4)+(v>>4);
    if (lo>9) { lo+=6; ++hi; }
    if (hi>9) hi+=6;
    setFlag(C,hi>15);
    a_=static_cast<u8>(((hi<<4)&0xf0)|(lo&0x0f));
}

void M6502::sbc(u8 v) {
    const int borrow=flag(C)?0:1;
    const int diff=static_cast<int>(a_)-static_cast<int>(v)-borrow;
    const u8 br=static_cast<u8>(diff);
    setFlag(V, (((a_^br)&(a_^v))&0x80)!=0);
    setFlag(C,diff>=0);
    if (!flag(D)) { a_=br; setNZ(a_); return; }
    setNZ(br);
    int al=(a_&0x0f)-(v&0x0f)-borrow;
    int ah=(a_>>4)-(v>>4);
    if (al<0) { al-=6; --ah; }
    if (ah<0) ah-=6;
    a_=static_cast<u8>(((ah<<4)&0xf0)|(al&0x0f));
}

void M6502::branch(bool cond) {
    const int8_t off=static_cast<int8_t>(fetch());
    if (!cond) return;
    u16 old=pc_; idle(pc_); pc_=static_cast<u16>(pc_+off);
    if ((old^pc_)&0xff00) idle(static_cast<u16>((old&0xff00)|(pc_&0x00ff)));
}

void M6502::interrupt(u16 vector,bool brk) {
    // BRK has consumed its opcode and padding byte before entering here. For a
    // hardware IRQ, step() has already performed the SYNC opcode-prefetch cycle
    // at the current PC and intentionally did not advance PC. This extra read is
    // the second interrupt-entry bus cycle, matching the NMOS 6502 sequence.
    if (!brk) idle(pc_);
    push(static_cast<u8>(pc_>>8)); push(static_cast<u8>(pc_));
    push(static_cast<u8>((p_|U|(brk?B:0)) & (brk?0xff:static_cast<u8>(~B))));
    setFlag(I,true);
    u8 lo=rd(vector),hi=rd(static_cast<u16>(vector+1)); pc_=static_cast<u16>(lo|(hi<<8));
    irq_sample_i_=true;
}

int M6502::step() {
    if (!bus_) return 0;
    const u64 before=cycles_;

    // On an NMOS 6502 the interrupt decision belongs to the opcode-prefetch/SYNC
    // boundary. Missile Command is unusually sensitive to this because the board
    // clocks its IRQ latch from SYNC and also gates MADSEL with the latched IRQ pin.
    // Perform the opcode fetch first so read6502(sync=true) can latch the new IRQ
    // state. If IRQ is accepted, discard the fetched opcode and DO NOT increment PC.
    // The interrupt entry then supplies the remaining six cycles for a 7-cycle IRQ.
    const u8 op=rd(pc_,true);
    if (bus_->irqLine() && !irq_sample_i_) {
        interrupt(0xfffe,false);
        return static_cast<int>(cycles_-before);
    }
    ++pc_;

    const bool i_before=flag(I);
    bool sample_i_before_change=false;
    switch(op) {
        // ORA
        case 0x09: a_|=fetch(); setNZ(a_); break; case 0x05:a_|=rd(zp());setNZ(a_);break;
        case 0x15:a_|=rd(zpx());setNZ(a_);break; case 0x0d:a_|=rd(abs());setNZ(a_);break;
        case 0x1d:a_|=rd(absx());setNZ(a_);break; case 0x19:a_|=rd(absy());setNZ(a_);break;
        case 0x01:a_|=rd(indx());setNZ(a_);break; case 0x11:a_|=rd(indy());setNZ(a_);break;
        // AND
        case 0x29:a_&=fetch();setNZ(a_);break; case 0x25:a_&=rd(zp());setNZ(a_);break;
        case 0x35:a_&=rd(zpx());setNZ(a_);break; case 0x2d:a_&=rd(abs());setNZ(a_);break;
        case 0x3d:a_&=rd(absx());setNZ(a_);break; case 0x39:a_&=rd(absy());setNZ(a_);break;
        case 0x21:a_&=rd(indx());setNZ(a_);break; case 0x31:a_&=rd(indy());setNZ(a_);break;
        // EOR
        case 0x49:a_^=fetch();setNZ(a_);break; case 0x45:a_^=rd(zp());setNZ(a_);break;
        case 0x55:a_^=rd(zpx());setNZ(a_);break; case 0x4d:a_^=rd(abs());setNZ(a_);break;
        case 0x5d:a_^=rd(absx());setNZ(a_);break; case 0x59:a_^=rd(absy());setNZ(a_);break;
        case 0x41:a_^=rd(indx());setNZ(a_);break; case 0x51:a_^=rd(indy());setNZ(a_);break;
        // ADC/SBC
        case 0x69:adc(fetch());break;case 0x65:adc(rd(zp()));break;case 0x75:adc(rd(zpx()));break;
        case 0x6d:adc(rd(abs()));break;case 0x7d:adc(rd(absx()));break;case 0x79:adc(rd(absy()));break;
        case 0x61:adc(rd(indx()));break;case 0x71:adc(rd(indy()));break;
        case 0xe9:case 0xeb:sbc(fetch());break;case 0xe5:sbc(rd(zp()));break;case 0xf5:sbc(rd(zpx()));break;
        case 0xed:sbc(rd(abs()));break;case 0xfd:sbc(rd(absx()));break;case 0xf9:sbc(rd(absy()));break;
        case 0xe1:sbc(rd(indx()));break;case 0xf1:sbc(rd(indy()));break;
        // Loads
        case 0xa9:a_=fetch();setNZ(a_);break;case 0xa5:a_=rd(zp());setNZ(a_);break;case 0xb5:a_=rd(zpx());setNZ(a_);break;
        case 0xad:a_=rd(abs());setNZ(a_);break;case 0xbd:a_=rd(absx());setNZ(a_);break;case 0xb9:a_=rd(absy());setNZ(a_);break;
        case 0xa1:a_=rd(indx());setNZ(a_);break;case 0xb1:a_=rd(indy());setNZ(a_);break;
        case 0xa2:x_=fetch();setNZ(x_);break;case 0xa6:x_=rd(zp());setNZ(x_);break;case 0xb6:x_=rd(zpy());setNZ(x_);break;
        case 0xae:x_=rd(abs());setNZ(x_);break;case 0xbe:x_=rd(absy());setNZ(x_);break;
        case 0xa0:y_=fetch();setNZ(y_);break;case 0xa4:y_=rd(zp());setNZ(y_);break;case 0xb4:y_=rd(zpx());setNZ(y_);break;
        case 0xac:y_=rd(abs());setNZ(y_);break;case 0xbc:y_=rd(absx());setNZ(y_);break;
        // Stores
        case 0x85:wr(zp(),a_);break;case 0x95:wr(zpx(true),a_);break;case 0x8d:wr(abs(),a_);break;
        case 0x9d:wr(absx(true),a_);break;case 0x99:wr(absy(true),a_);break;case 0x81:wr(indx(),a_);break;case 0x91:wr(indy(true),a_);break;
        case 0x86:wr(zp(),x_);break;case 0x96:wr(zpy(true),x_);break;case 0x8e:wr(abs(),x_);break;
        case 0x84:wr(zp(),y_);break;case 0x94:wr(zpx(true),y_);break;case 0x8c:wr(abs(),y_);break;
        // Transfers
        case 0xaa:idle(pc_);x_=a_;setNZ(x_);break;case 0x8a:idle(pc_);a_=x_;setNZ(a_);break;
        case 0xa8:idle(pc_);y_=a_;setNZ(y_);break;case 0x98:idle(pc_);a_=y_;setNZ(a_);break;
        case 0xba:idle(pc_);x_=s_;setNZ(x_);break;case 0x9a:idle(pc_);s_=x_;break;
        // INC/DEC regs
        case 0xe8:idle(pc_);++x_;setNZ(x_);break;case 0xca:idle(pc_);--x_;setNZ(x_);break;
        case 0xc8:idle(pc_);++y_;setNZ(y_);break;case 0x88:idle(pc_);--y_;setNZ(y_);break;
        // INC/DEC memory
        case 0xe6:rmw(zp(),[&](u8 v){++v;setNZ(v);return v;});break;case 0xf6:rmw(zpx(true),[&](u8 v){++v;setNZ(v);return v;});break;
        case 0xee:rmw(abs(),[&](u8 v){++v;setNZ(v);return v;});break;case 0xfe:rmw(absx(true),[&](u8 v){++v;setNZ(v);return v;});break;
        case 0xc6:rmw(zp(),[&](u8 v){--v;setNZ(v);return v;});break;case 0xd6:rmw(zpx(true),[&](u8 v){--v;setNZ(v);return v;});break;
        case 0xce:rmw(abs(),[&](u8 v){--v;setNZ(v);return v;});break;case 0xde:rmw(absx(true),[&](u8 v){--v;setNZ(v);return v;});break;
        // ASL/LSR/ROL/ROR accumulator
        case 0x0a:idle(pc_);setFlag(C,a_&0x80);a_<<=1;setNZ(a_);break;
        case 0x4a:idle(pc_);setFlag(C,a_&1);a_>>=1;setNZ(a_);break;
        case 0x2a:{idle(pc_);bool c=flag(C);setFlag(C,a_&0x80);a_=static_cast<u8>((a_<<1)|(c?1:0));setNZ(a_);break;}
        case 0x6a:{idle(pc_);bool c=flag(C);setFlag(C,a_&1);a_=static_cast<u8>((a_>>1)|(c?0x80:0));setNZ(a_);break;}
#define RMW_CASES(OPZ,OPZX,OPA,OPAX,BODY) \
        case OPZ:rmw(zp(),[&](u8 v){BODY;return v;});break; \
        case OPZX:rmw(zpx(true),[&](u8 v){BODY;return v;});break; \
        case OPA:rmw(abs(),[&](u8 v){BODY;return v;});break; \
        case OPAX:rmw(absx(true),[&](u8 v){BODY;return v;});break;
        RMW_CASES(0x06,0x16,0x0e,0x1e, setFlag(C,v&0x80);v=static_cast<u8>(v<<1);setNZ(v))
        RMW_CASES(0x46,0x56,0x4e,0x5e, setFlag(C,v&1);v=static_cast<u8>(v>>1);setNZ(v))
        RMW_CASES(0x26,0x36,0x2e,0x3e, {bool c=flag(C);setFlag(C,v&0x80);v=static_cast<u8>((v<<1)|(c?1:0));setNZ(v);})
        RMW_CASES(0x66,0x76,0x6e,0x7e, {bool c=flag(C);setFlag(C,v&1);v=static_cast<u8>((v>>1)|(c?0x80:0));setNZ(v);})
#undef RMW_CASES
        // BIT
        case 0x24:{u8 v=rd(zp());setFlag(Z,(a_&v)==0);setFlag(N,v&0x80);setFlag(V,v&0x40);break;}
        case 0x2c:{u8 v=rd(abs());setFlag(Z,(a_&v)==0);setFlag(N,v&0x80);setFlag(V,v&0x40);break;}
        // CMP/CPX/CPY
        case 0xc9:compare(a_,fetch());break;case 0xc5:compare(a_,rd(zp()));break;case 0xd5:compare(a_,rd(zpx()));break;
        case 0xcd:compare(a_,rd(abs()));break;case 0xdd:compare(a_,rd(absx()));break;case 0xd9:compare(a_,rd(absy()));break;
        case 0xc1:compare(a_,rd(indx()));break;case 0xd1:compare(a_,rd(indy()));break;
        case 0xe0:compare(x_,fetch());break;case 0xe4:compare(x_,rd(zp()));break;case 0xec:compare(x_,rd(abs()));break;
        case 0xc0:compare(y_,fetch());break;case 0xc4:compare(y_,rd(zp()));break;case 0xcc:compare(y_,rd(abs()));break;
        // Branches
        case 0x10:branch(!flag(N));break;case 0x30:branch(flag(N));break;case 0x50:branch(!flag(V));break;case 0x70:branch(flag(V));break;
        case 0x90:branch(!flag(C));break;case 0xb0:branch(flag(C));break;case 0xd0:branch(!flag(Z));break;case 0xf0:branch(flag(Z));break;
        // Jumps/subroutines
        case 0x4c:pc_=fetch16();break;
        case 0x6c:{u16 ptr=fetch16();u8 lo=rd(ptr);u16 hiaddr=static_cast<u16>((ptr&0xff00)|static_cast<u8>(ptr+1));u8 hi=rd(hiaddr);pc_=static_cast<u16>(lo|(hi<<8));break;}
        case 0x20:{u8 lo=fetch();idle(static_cast<u16>(0x0100|s_));u16 ret=pc_;push(static_cast<u8>(ret>>8));push(static_cast<u8>(ret));u8 hi=fetch();pc_=static_cast<u16>(lo|(hi<<8));break;}
        case 0x60:{idle(pc_);idle(static_cast<u16>(0x0100|s_));u8 lo=pull();u8 hi=pull();pc_=static_cast<u16>((lo|(hi<<8))+1);idle(pc_);break;}
        case 0x40:{idle(pc_);idle(static_cast<u16>(0x0100|s_));p_=static_cast<u8>((pull()&~B)|U);u8 lo=pull();u8 hi=pull();pc_=static_cast<u16>(lo|(hi<<8));break;}
        // Stack
        case 0x48:idle(pc_);push(a_);break;case 0x08:idle(pc_);push(static_cast<u8>(p_|B|U));break;
        case 0x68:idle(pc_);idle(static_cast<u16>(0x0100|s_));a_=pull();setNZ(a_);break;
        case 0x28:idle(pc_);idle(static_cast<u16>(0x0100|s_));p_=static_cast<u8>((pull()&~B)|U);sample_i_before_change=true;break;
        // Flags
        case 0x18:idle(pc_);setFlag(C,false);break;case 0x38:idle(pc_);setFlag(C,true);break;
        case 0x58:idle(pc_);setFlag(I,false);sample_i_before_change=true;break;case 0x78:idle(pc_);setFlag(I,true);sample_i_before_change=true;break;
        case 0xb8:idle(pc_);setFlag(V,false);break;case 0xd8:idle(pc_);setFlag(D,false);break;case 0xf8:idle(pc_);setFlag(D,true);break;
        // BRK/NOP
        case 0x00:fetch();interrupt(0xfffe,true);break;
        case 0xea:idle(pc_);break;

        // Common NMOS undocumented NOPs. Correct lengths/timing avoids desync if a ROM uses them.
        case 0x1a:case 0x3a:case 0x5a:case 0x7a:case 0xda:case 0xfa: idle(pc_);break;
        case 0x80:case 0x82:case 0x89:case 0xc2:case 0xe2: (void)fetch();break;
        case 0x04:case 0x44:case 0x64: (void)rd(zp());break;
        case 0x14:case 0x34:case 0x54:case 0x74:case 0xd4:case 0xf4: (void)rd(zpx());break;
        case 0x0c:(void)rd(abs());break;
        case 0x1c:case 0x3c:case 0x5c:case 0x7c:case 0xdc:case 0xfc:(void)rd(absx());break;

        // LAX/SAX (widely used stable undocumented ops)
        case 0xa7:a_=x_=rd(zp());setNZ(a_);break;case 0xb7:a_=x_=rd(zpy());setNZ(a_);break;
        case 0xaf:a_=x_=rd(abs());setNZ(a_);break;case 0xbf:a_=x_=rd(absy());setNZ(a_);break;
        case 0xa3:a_=x_=rd(indx());setNZ(a_);break;case 0xb3:a_=x_=rd(indy());setNZ(a_);break;
        case 0x87:wr(zp(),static_cast<u8>(a_&x_));break;case 0x97:wr(zpy(true),static_cast<u8>(a_&x_));break;
        case 0x8f:wr(abs(),static_cast<u8>(a_&x_));break;case 0x83:wr(indx(),static_cast<u8>(a_&x_));break;

        default:
            // JAM/unstable illegal opcode: keep deterministic and visible rather than hanging host.
            idle(pc_);
            break;
    }
    p_ |= U;
    // Most instructions expose their final I flag at the next prefetch. CLI,
    // SEI and PLP are the NMOS exceptions: I changes *after* that prefetch, so
    // the next interrupt decision must use the value from before the change.
    irq_sample_i_ = sample_i_before_change ? i_before : flag(I);
    return static_cast<int>(cycles_-before);
}

} // namespace board_missilecommand
