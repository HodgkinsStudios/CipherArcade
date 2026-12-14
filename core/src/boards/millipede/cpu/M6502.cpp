// Created by Jacob Hodgkins
#include "M6502.h"
#include "../core/Bus.h"

namespace board_millipede {

M6502::M6502()
    : bus_(0), pc_(0), a_(0), x_(0), y_(0), sp_(0xfd), p_(U|I),
      irq_line_(false), total_cycles_(0), unimplemented_opcodes_(0) {}

u8 M6502::rd(u16 a) { return bus_ ? bus_->read(a) : 0xff; }
void M6502::wr(u16 a, u8 v) { if (bus_) bus_->write(a, v); }
u16 M6502::rd16(u16 a) { const u8 lo=rd(a); const u8 hi=rd(static_cast<u16>(a+1)); return static_cast<u16>(lo | (hi<<8)); }
u16 M6502::rd16bug(u16 a) { const u8 lo=rd(a); const u16 b=static_cast<u16>((a&0xff00)|((a+1)&0x00ff)); return static_cast<u16>(lo | (rd(b)<<8)); }
u8 M6502::fetch8() { return rd(pc_++); }
u16 M6502::fetch16() { const u8 lo=fetch8(); return static_cast<u16>(lo | (fetch8()<<8)); }
void M6502::push(u8 v) { wr(static_cast<u16>(0x100|sp_), v); --sp_; }
u8 M6502::pull() { ++sp_; return rd(static_cast<u16>(0x100|sp_)); }
void M6502::setNZ(u8 v) { setFlag(Z, v==0); setFlag(N, (v&0x80)!=0); }

u16 M6502::zp() { return fetch8(); }
u16 M6502::zpx() { return static_cast<u8>(fetch8()+x_); }
u16 M6502::zpy() { return static_cast<u8>(fetch8()+y_); }
u16 M6502::abs() { return fetch16(); }
u16 M6502::absx(bool& cross) { u16 b=fetch16(); u16 a=static_cast<u16>(b+x_); cross=(b&0xff00)!=(a&0xff00); return a; }
u16 M6502::absy(bool& cross) { u16 b=fetch16(); u16 a=static_cast<u16>(b+y_); cross=(b&0xff00)!=(a&0xff00); return a; }
u16 M6502::indx() { u8 z=static_cast<u8>(fetch8()+x_); return static_cast<u16>(rd(z) | (rd(static_cast<u8>(z+1))<<8)); }
u16 M6502::indy(bool& cross) { u8 z=fetch8(); u16 b=static_cast<u16>(rd(z)|(rd(static_cast<u8>(z+1))<<8)); u16 a=static_cast<u16>(b+y_); cross=(b&0xff00)!=(a&0xff00); return a; }

void M6502::adc(u8 v) {
    const u8 oldA=a_; const int carry=flag(C)?1:0;
    const unsigned bin=static_cast<unsigned>(oldA)+v+carry;
    if (flag(D)) {
        // Original NMOS 6502 decimal behavior. N/V are derived from the
        // decimal intermediate high nibble (after low-digit correction but
        // before high-digit correction), while Z follows the low 8 bits of
        // the binary sum. This matches MAME's m6502_device::do_adc_d and is
        // observably different from the common simplified BCD implementation.
        unsigned lo=(oldA&0x0f)+(v&0x0f)+static_cast<unsigned>(carry);
        if(lo>9)lo+=6;
        unsigned hi=(oldA>>4)+(v>>4)+(lo>15?1u:0u);
        setFlag(Z,static_cast<u8>(bin)==0);
        setFlag(N,(hi&8u)!=0);
        setFlag(V,((~(oldA^v)&(oldA^static_cast<u8>(hi<<4)))&0x80u)!=0);
        if(hi>9)hi+=6;
        setFlag(C,hi>15);
        a_=static_cast<u8>((hi<<4)|(lo&0x0f));
    } else {
        setFlag(V, ((~(oldA^v) & (oldA^static_cast<u8>(bin))) & 0x80)!=0);
        setFlag(C, bin>0xff);
        a_=static_cast<u8>(bin);
        setNZ(a_);
    }
}

void M6502::sbc(u8 v) {
    const u8 oldA=a_; const int borrow=flag(C)?0:1;
    const int bin=static_cast<int>(oldA)-static_cast<int>(v)-borrow;
    const u8 bin8=static_cast<u8>(bin);
    setFlag(V, (((oldA^v)&(oldA^bin8))&0x80)!=0);
    setFlag(C, bin>=0);
    if (flag(D)) {
        int al=(oldA&0x0f)-(v&0x0f)-borrow;
        int ah=(oldA>>4)-(v>>4);
        if (al<0) { al-=6; --ah; }
        if (ah<0) ah-=6;
        const u8 hiNibble=static_cast<u8>(ah);
        const u8 loNibble=static_cast<u8>(al);
        a_=static_cast<u8>((static_cast<u8>(hiNibble<<4)&0xf0u)|(loNibble&0x0fu));
        // On NMOS parts N/Z/V are taken from the binary subtraction path.
        setFlag(Z, bin8==0);
        setFlag(N, (bin8&0x80)!=0);
    } else {
        a_=bin8;
        setNZ(a_);
    }
}

void M6502::cmp(u8 r,u8 v) { const unsigned t=static_cast<unsigned>(r)-v; setFlag(C,r>=v); setNZ(static_cast<u8>(t)); }
u8 M6502::asl(u8 v){ setFlag(C,(v&0x80)!=0); v=static_cast<u8>(v<<1); setNZ(v); return v; }
u8 M6502::lsr(u8 v){ setFlag(C,(v&1)!=0); v=static_cast<u8>(v>>1); setNZ(v); return v; }
u8 M6502::rol(u8 v){ const int c=flag(C)?1:0; setFlag(C,(v&0x80)!=0); v=static_cast<u8>((v<<1)|c); setNZ(v); return v; }
u8 M6502::ror(u8 v){ const int c=flag(C)?0x80:0; setFlag(C,(v&1)!=0); v=static_cast<u8>((v>>1)|c); setNZ(v); return v; }

int M6502::branch(bool take) {
    const int8_t off=static_cast<int8_t>(fetch8());
    int c=2;
    if (take) { const u16 old=pc_; pc_=static_cast<u16>(pc_+off); ++c; if ((old&0xff00)!=(pc_&0xff00)) ++c; }
    return c;
}

int M6502::serviceInterrupt(u16 vector, bool brk) {
    push(static_cast<u8>(pc_>>8)); push(static_cast<u8>(pc_));
    u8 status=static_cast<u8>(p_|U);
    if (brk) status|=B; else status&=~B;
    push(status); setFlag(I,true); pc_=rd16(vector); return 7;
}

void M6502::reset() {
    a_=x_=y_=0; sp_=0xfd; p_=U|I; irq_line_=false; total_cycles_=0; unimplemented_opcodes_=0;
    pc_=rd16(0xfffc);
}

int M6502::step() {
    if (!bus_) return 1;
    if (irq_line_ && !flag(I)) { const int c=serviceInterrupt(0xfffe,false); total_cycles_+=c; return c; }

    const u8 op=fetch8();
    bool cross=false; u16 ad=0; u8 v=0; int c=0;
    switch(op) {
        // BRK / flow / flags / stack
        case 0x00: ++pc_; c=serviceInterrupt(0xfffe,true); break;
        case 0x20: { u16 target=fetch16(); u16 ret=static_cast<u16>(pc_-1); push(static_cast<u8>(ret>>8)); push(static_cast<u8>(ret)); pc_=target; c=6; } break;
        case 0x40: p_=static_cast<u8>((pull()&~B)|U); {u8 lo=pull(); pc_=static_cast<u16>(lo|(pull()<<8));} c=6; break;
        case 0x60: {u8 lo=pull(); pc_=static_cast<u16>((lo|(pull()<<8))+1);} c=6; break;
        case 0x4c: pc_=fetch16(); c=3; break;
        case 0x6c: pc_=rd16bug(fetch16()); c=5; break;
        case 0x08: push(static_cast<u8>(p_|B|U)); c=3; break;
        case 0x28: p_=static_cast<u8>((pull()&~B)|U); c=4; break;
        case 0x48: push(a_); c=3; break;
        case 0x68: a_=pull(); setNZ(a_); c=4; break;
        case 0x18: setFlag(C,false); c=2; break; case 0x38: setFlag(C,true); c=2; break;
        case 0x58: setFlag(I,false); c=2; break; case 0x78: setFlag(I,true); c=2; break;
        case 0xb8: setFlag(V,false); c=2; break; case 0xd8: setFlag(D,false); c=2; break; case 0xf8: setFlag(D,true); c=2; break;
        case 0xea: c=2; break;

        // branches
        case 0x10: c=branch(!flag(N)); break; case 0x30: c=branch(flag(N)); break;
        case 0x50: c=branch(!flag(V)); break; case 0x70: c=branch(flag(V)); break;
        case 0x90: c=branch(!flag(C)); break; case 0xb0: c=branch(flag(C)); break;
        case 0xd0: c=branch(!flag(Z)); break; case 0xf0: c=branch(flag(Z)); break;

        // transfers and increments/decrements
        case 0xaa: x_=a_; setNZ(x_); c=2; break; case 0x8a: a_=x_; setNZ(a_); c=2; break;
        case 0xa8: y_=a_; setNZ(y_); c=2; break; case 0x98: a_=y_; setNZ(a_); c=2; break;
        case 0xba: x_=sp_; setNZ(x_); c=2; break; case 0x9a: sp_=x_; c=2; break;
        case 0xe8: ++x_; setNZ(x_); c=2; break; case 0xca: --x_; setNZ(x_); c=2; break;
        case 0xc8: ++y_; setNZ(y_); c=2; break; case 0x88: --y_; setNZ(y_); c=2; break;

        // LDA
        case 0xa9:a_=fetch8();setNZ(a_);c=2;break; case 0xa5:a_=rd(zp());setNZ(a_);c=3;break; case 0xb5:a_=rd(zpx());setNZ(a_);c=4;break;
        case 0xad:a_=rd(abs());setNZ(a_);c=4;break; case 0xbd:a_=rd(absx(cross));setNZ(a_);c=4+(cross?1:0);break;
        case 0xb9:a_=rd(absy(cross));setNZ(a_);c=4+(cross?1:0);break; case 0xa1:a_=rd(indx());setNZ(a_);c=6;break;
        case 0xb1:a_=rd(indy(cross));setNZ(a_);c=5+(cross?1:0);break;
        // LDX
        case 0xa2:x_=fetch8();setNZ(x_);c=2;break; case 0xa6:x_=rd(zp());setNZ(x_);c=3;break; case 0xb6:x_=rd(zpy());setNZ(x_);c=4;break;
        case 0xae:x_=rd(abs());setNZ(x_);c=4;break; case 0xbe:x_=rd(absy(cross));setNZ(x_);c=4+(cross?1:0);break;
        // LDY
        case 0xa0:y_=fetch8();setNZ(y_);c=2;break; case 0xa4:y_=rd(zp());setNZ(y_);c=3;break; case 0xb4:y_=rd(zpx());setNZ(y_);c=4;break;
        case 0xac:y_=rd(abs());setNZ(y_);c=4;break; case 0xbc:y_=rd(absx(cross));setNZ(y_);c=4+(cross?1:0);break;
        // STA/STX/STY
        case 0x85:wr(zp(),a_);c=3;break; case 0x95:wr(zpx(),a_);c=4;break; case 0x8d:wr(abs(),a_);c=4;break;
        case 0x9d:ad=absx(cross);wr(ad,a_);c=5;break; case 0x99:ad=absy(cross);wr(ad,a_);c=5;break; case 0x81:wr(indx(),a_);c=6;break; case 0x91:ad=indy(cross);wr(ad,a_);c=6;break;
        case 0x86:wr(zp(),x_);c=3;break; case 0x96:wr(zpy(),x_);c=4;break; case 0x8e:wr(abs(),x_);c=4;break;
        case 0x84:wr(zp(),y_);c=3;break; case 0x94:wr(zpx(),y_);c=4;break; case 0x8c:wr(abs(),y_);c=4;break;

        // ORA
        case 0x09:a_|=fetch8();setNZ(a_);c=2;break; case 0x05:a_|=rd(zp());setNZ(a_);c=3;break; case 0x15:a_|=rd(zpx());setNZ(a_);c=4;break;
        case 0x0d:a_|=rd(abs());setNZ(a_);c=4;break; case 0x1d:a_|=rd(absx(cross));setNZ(a_);c=4+(cross?1:0);break;
        case 0x19:a_|=rd(absy(cross));setNZ(a_);c=4+(cross?1:0);break; case 0x01:a_|=rd(indx());setNZ(a_);c=6;break;
        case 0x11:a_|=rd(indy(cross));setNZ(a_);c=5+(cross?1:0);break;
        // AND
        case 0x29:a_&=fetch8();setNZ(a_);c=2;break; case 0x25:a_&=rd(zp());setNZ(a_);c=3;break; case 0x35:a_&=rd(zpx());setNZ(a_);c=4;break;
        case 0x2d:a_&=rd(abs());setNZ(a_);c=4;break; case 0x3d:a_&=rd(absx(cross));setNZ(a_);c=4+(cross?1:0);break;
        case 0x39:a_&=rd(absy(cross));setNZ(a_);c=4+(cross?1:0);break; case 0x21:a_&=rd(indx());setNZ(a_);c=6;break;
        case 0x31:a_&=rd(indy(cross));setNZ(a_);c=5+(cross?1:0);break;
        // EOR
        case 0x49:a_^=fetch8();setNZ(a_);c=2;break; case 0x45:a_^=rd(zp());setNZ(a_);c=3;break; case 0x55:a_^=rd(zpx());setNZ(a_);c=4;break;
        case 0x4d:a_^=rd(abs());setNZ(a_);c=4;break; case 0x5d:a_^=rd(absx(cross));setNZ(a_);c=4+(cross?1:0);break;
        case 0x59:a_^=rd(absy(cross));setNZ(a_);c=4+(cross?1:0);break; case 0x41:a_^=rd(indx());setNZ(a_);c=6;break;
        case 0x51:a_^=rd(indy(cross));setNZ(a_);c=5+(cross?1:0);break;

        // ADC/SBC
        case 0x69:adc(fetch8());c=2;break; case 0x65:adc(rd(zp()));c=3;break; case 0x75:adc(rd(zpx()));c=4;break;
        case 0x6d:adc(rd(abs()));c=4;break; case 0x7d:adc(rd(absx(cross)));c=4+(cross?1:0);break; case 0x79:adc(rd(absy(cross)));c=4+(cross?1:0);break;
        case 0x61:adc(rd(indx()));c=6;break; case 0x71:adc(rd(indy(cross)));c=5+(cross?1:0);break;
        case 0xe9:case 0xeb:sbc(fetch8());c=2;break; case 0xe5:sbc(rd(zp()));c=3;break; case 0xf5:sbc(rd(zpx()));c=4;break;
        case 0xed:sbc(rd(abs()));c=4;break; case 0xfd:sbc(rd(absx(cross)));c=4+(cross?1:0);break; case 0xf9:sbc(rd(absy(cross)));c=4+(cross?1:0);break;
        case 0xe1:sbc(rd(indx()));c=6;break; case 0xf1:sbc(rd(indy(cross)));c=5+(cross?1:0);break;

        // CMP/CPX/CPY
        case 0xc9:cmp(a_,fetch8());c=2;break; case 0xc5:cmp(a_,rd(zp()));c=3;break; case 0xd5:cmp(a_,rd(zpx()));c=4;break;
        case 0xcd:cmp(a_,rd(abs()));c=4;break; case 0xdd:cmp(a_,rd(absx(cross)));c=4+(cross?1:0);break; case 0xd9:cmp(a_,rd(absy(cross)));c=4+(cross?1:0);break;
        case 0xc1:cmp(a_,rd(indx()));c=6;break; case 0xd1:cmp(a_,rd(indy(cross)));c=5+(cross?1:0);break;
        case 0xe0:cmp(x_,fetch8());c=2;break; case 0xe4:cmp(x_,rd(zp()));c=3;break; case 0xec:cmp(x_,rd(abs()));c=4;break;
        case 0xc0:cmp(y_,fetch8());c=2;break; case 0xc4:cmp(y_,rd(zp()));c=3;break; case 0xcc:cmp(y_,rd(abs()));c=4;break;

        // BIT
        case 0x24:v=rd(zp());setFlag(Z,(a_&v)==0);setFlag(V,(v&0x40)!=0);setFlag(N,(v&0x80)!=0);c=3;break;
        case 0x2c:v=rd(abs());setFlag(Z,(a_&v)==0);setFlag(V,(v&0x40)!=0);setFlag(N,(v&0x80)!=0);c=4;break;

        // ASL
        case 0x0a:a_=asl(a_);c=2;break; case 0x06:ad=zp();v=asl(rd(ad));wr(ad,v);c=5;break; case 0x16:ad=zpx();v=asl(rd(ad));wr(ad,v);c=6;break;
        case 0x0e:ad=abs();v=asl(rd(ad));wr(ad,v);c=6;break; case 0x1e:ad=absx(cross);v=asl(rd(ad));wr(ad,v);c=7;break;
        // LSR
        case 0x4a:a_=lsr(a_);c=2;break; case 0x46:ad=zp();v=lsr(rd(ad));wr(ad,v);c=5;break; case 0x56:ad=zpx();v=lsr(rd(ad));wr(ad,v);c=6;break;
        case 0x4e:ad=abs();v=lsr(rd(ad));wr(ad,v);c=6;break; case 0x5e:ad=absx(cross);v=lsr(rd(ad));wr(ad,v);c=7;break;
        // ROL
        case 0x2a:a_=rol(a_);c=2;break; case 0x26:ad=zp();v=rol(rd(ad));wr(ad,v);c=5;break; case 0x36:ad=zpx();v=rol(rd(ad));wr(ad,v);c=6;break;
        case 0x2e:ad=abs();v=rol(rd(ad));wr(ad,v);c=6;break; case 0x3e:ad=absx(cross);v=rol(rd(ad));wr(ad,v);c=7;break;
        // ROR
        case 0x6a:a_=ror(a_);c=2;break; case 0x66:ad=zp();v=ror(rd(ad));wr(ad,v);c=5;break; case 0x76:ad=zpx();v=ror(rd(ad));wr(ad,v);c=6;break;
        case 0x6e:ad=abs();v=ror(rd(ad));wr(ad,v);c=6;break; case 0x7e:ad=absx(cross);v=ror(rd(ad));wr(ad,v);c=7;break;

        // INC/DEC
        case 0xe6:ad=zp();v=static_cast<u8>(rd(ad)+1);wr(ad,v);setNZ(v);c=5;break; case 0xf6:ad=zpx();v=static_cast<u8>(rd(ad)+1);wr(ad,v);setNZ(v);c=6;break;
        case 0xee:ad=abs();v=static_cast<u8>(rd(ad)+1);wr(ad,v);setNZ(v);c=6;break; case 0xfe:ad=absx(cross);v=static_cast<u8>(rd(ad)+1);wr(ad,v);setNZ(v);c=7;break;
        case 0xc6:ad=zp();v=static_cast<u8>(rd(ad)-1);wr(ad,v);setNZ(v);c=5;break; case 0xd6:ad=zpx();v=static_cast<u8>(rd(ad)-1);wr(ad,v);setNZ(v);c=6;break;
        case 0xce:ad=abs();v=static_cast<u8>(rd(ad)-1);wr(ad,v);setNZ(v);c=6;break; case 0xde:ad=absx(cross);v=static_cast<u8>(rd(ad)-1);wr(ad,v);setNZ(v);c=7;break;

        // Common NMOS undocumented NOPs. They matter for robustness if a ROM
        // uses padding/timing opcodes, but do not alter architected state.
        case 0x1a:case 0x3a:case 0x5a:case 0x7a:case 0xda:case 0xfa:c=2;break;
        case 0x80:case 0x82:case 0x89:case 0xc2:case 0xe2:fetch8();c=2;break;
        case 0x04:case 0x44:case 0x64:fetch8();c=3;break;
        case 0x14:case 0x34:case 0x54:case 0x74:case 0xd4:case 0xf4:fetch8();c=4;break;
        case 0x0c:fetch16();c=4;break;
        case 0x1c:case 0x3c:case 0x5c:case 0x7c:case 0xdc:case 0xfc: ad=absx(cross); (void)ad; c=4+(cross?1:0); break;

        // Remaining illegal opcodes are treated as 2-cycle one-byte NOPs.
        // Millipede's canonical program ROM does not depend on unstable NMOS
        // opcodes; this prevents accidental lock-up on unmapped/corrupt data.
        default: ++unimplemented_opcodes_; c=2; break;
    }
    p_|=U; p_&=~B;
    total_cycles_+=static_cast<u64>(c);
    return c;
}

} // namespace board_millipede
