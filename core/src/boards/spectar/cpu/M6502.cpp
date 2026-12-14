#include "M6502.h"

namespace board_spectar {

M6502::M6502()
    : bus_(0), pc_(0), a_(0), x_(0), y_(0), sp_(0xfd), p_(U | I),
      irq_line_(false), irq_inhibit_one_(false), jammed_(false), last_opcode_(0), total_cycles_(0) {}

u16 M6502::fetch16() {
    const u8 lo = fetch8();
    const u8 hi = fetch8();
    return static_cast<u16>(lo | (static_cast<u16>(hi) << 8));
}

u16 M6502::read16(u16 a) {
    const u8 lo = rd(a);
    const u8 hi = rd(static_cast<u16>(a + 1));
    return static_cast<u16>(lo | (static_cast<u16>(hi) << 8));
}

u16 M6502::read16Bug(u16 a) {
    const u8 lo = rd(a);
    const u16 ah = static_cast<u16>(a & 0xff00);
    const u16 next = static_cast<u16>(ah | static_cast<u8>(a + 1));
    const u8 hi = rd(next);
    return static_cast<u16>(lo | (static_cast<u16>(hi) << 8));
}

u16 M6502::absx(bool& cross) {
    const u16 base = fetch16();
    const u16 out = static_cast<u16>(base + x_);
    cross = (base & 0xff00) != (out & 0xff00);
    return out;
}

u16 M6502::absy(bool& cross) {
    const u16 base = fetch16();
    const u16 out = static_cast<u16>(base + y_);
    cross = (base & 0xff00) != (out & 0xff00);
    return out;
}

u16 M6502::indx() {
    const u8 z = static_cast<u8>(fetch8() + x_);
    const u8 lo = rd(z);
    const u8 hi = rd(static_cast<u8>(z + 1));
    return static_cast<u16>(lo | (static_cast<u16>(hi) << 8));
}

u16 M6502::indy(bool& cross) {
    const u8 z = fetch8();
    const u16 base = static_cast<u16>(rd(z) | (static_cast<u16>(rd(static_cast<u8>(z + 1))) << 8));
    const u16 out = static_cast<u16>(base + y_);
    cross = (base & 0xff00) != (out & 0xff00);
    return out;
}

void M6502::reset() {
    a_ = x_ = y_ = 0;
    sp_ = 0xfd;
    p_ = U | I;
    irq_line_ = false;
    irq_inhibit_one_ = false;
    jammed_ = false;
    total_cycles_ = 0;
    last_opcode_ = 0;
    pc_ = read16(0xfffc);
}

void M6502::opCMP(u8 r, u8 v) {
    const u16 d = static_cast<u16>(r) - static_cast<u16>(v);
    setFlag(C, r >= v);
    setZN(static_cast<u8>(d));
}

u8 M6502::opASL(u8 v) {
    setFlag(C, (v & 0x80) != 0);
    v = static_cast<u8>(v << 1);
    setZN(v);
    return v;
}

u8 M6502::opLSR(u8 v) {
    setFlag(C, (v & 0x01) != 0);
    v = static_cast<u8>(v >> 1);
    setZN(v);
    return v;
}

u8 M6502::opROL(u8 v) {
    const bool oldC = flag(C);
    setFlag(C, (v & 0x80) != 0);
    v = static_cast<u8>((v << 1) | (oldC ? 1 : 0));
    setZN(v);
    return v;
}

u8 M6502::opROR(u8 v) {
    const bool oldC = flag(C);
    setFlag(C, (v & 0x01) != 0);
    v = static_cast<u8>((v >> 1) | (oldC ? 0x80 : 0));
    setZN(v);
    return v;
}

void M6502::opADC(u8 v) {
    const u8 oldA = a_;
    const int carry = flag(C) ? 1 : 0;

    if (flag(D)) {
        // NMOS 6502 decimal ADC flag behavior. N/V are derived from the
        // intermediate high-nibble path rather than from the final BCD byte.
        // This matches the transistor-era part used by Spectar and MAME's
        // current NMOS M6502 implementation.
        int al = (oldA & 0x0f) + (v & 0x0f) + carry;
        if (al > 9) al += 6;
        int ah = (oldA >> 4) + (v >> 4) + (al > 15 ? 1 : 0);

        const u8 binaryResult = static_cast<u8>(oldA + v + carry);
        setFlag(Z, binaryResult == 0);
        setFlag(N, (ah & 8) != 0);
        setFlag(V, ((~(oldA ^ v) & (oldA ^ static_cast<u8>(ah << 4))) & 0x80) != 0);

        if (ah > 9) ah += 6;
        setFlag(C, ah > 15);
        a_ = static_cast<u8>((ah << 4) | (al & 0x0f));
    } else {
        const u16 sum = static_cast<u16>(oldA) + static_cast<u16>(v) + carry;
        const u8 result = static_cast<u8>(sum);
        setFlag(V, ((~(oldA ^ v) & (oldA ^ result)) & 0x80) != 0);
        setFlag(C, sum > 0xff);
        a_ = result;
        setZN(a_);
    }
}

void M6502::opSBC(u8 v) {
    const u8 oldA = a_;
    const int borrow = flag(C) ? 0 : 1;
    const int binary = static_cast<int>(oldA) - static_cast<int>(v) - borrow;
    const u8 binaryResult = static_cast<u8>(binary);
    setFlag(V, (((oldA ^ binaryResult) & (oldA ^ v)) & 0x80) != 0);
    setFlag(C, binary >= 0);

    if (flag(D)) {
        int lo = (oldA & 0x0f) - (v & 0x0f) - borrow;
        int hi = (oldA >> 4) - (v >> 4);
        if (lo < 0) { lo -= 6; --hi; }
        if (hi < 0) hi -= 6;
        // Convert the possibly-negative adjusted BCD high nibble through u8
        // before shifting. Shifting a negative signed value is undefined in C++
        // and can be miscompiled under -O3/LTO even though two's-complement hosts
        // appear to produce the intended nibble.
        const u8 hiNibble = static_cast<u8>(hi);
        a_ = static_cast<u8>((static_cast<unsigned>(hiNibble) << 4) | (lo & 0x0f));
        setFlag(Z, binaryResult == 0);
        setFlag(N, (binaryResult & 0x80) != 0);
    } else {
        a_ = binaryResult;
        setZN(a_);
    }
}

int M6502::branch(bool cond) {
    const signed char rel = static_cast<signed char>(fetch8());
    if (!cond) return 2;
    const u16 old = pc_;
    pc_ = static_cast<u16>(pc_ + rel);
    return 3 + (((old ^ pc_) & 0xff00) ? 1 : 0);
}

int M6502::serviceIRQ() {
    push(static_cast<u8>(pc_ >> 8));
    push(static_cast<u8>(pc_));
    push(static_cast<u8>((p_ & ~B) | U));
    setFlag(I, true);
    pc_ = read16(0xfffe);
    return 7;
}

int M6502::illegalNOP(u8 opcode) {
    // Common NMOS 6502 undocumented NOPs. Spectar's production ROM uses
    // official opcodes, but tolerating these makes the core less brittle.
    switch (opcode) {
        case 0x04: case 0x44: case 0x64: fetch8(); return 3;
        case 0x0c: fetch16(); return 4;
        case 0x14: case 0x34: case 0x54: case 0x74: case 0xd4: case 0xf4:
            fetch8(); return 4;
        case 0x1a: case 0x3a: case 0x5a: case 0x7a: case 0xda: case 0xfa:
            return 2;
        case 0x80: case 0x82: case 0x89: case 0xc2: case 0xe2:
            fetch8(); return 2;
        case 0x1c: case 0x3c: case 0x5c: case 0x7c: case 0xdc: case 0xfc: {
            bool cross = false; (void)absx(cross); return 4 + (cross ? 1 : 0);
        }
        default:
            // KIL/unknown: stop advancing meaningful CPU state, but return a
            // cycle so callers cannot spin forever.
            jammed_ = true;
            return 1;
    }
}

int M6502::step() {
    if (!bus_ || jammed_) return 0;

    // The NMOS 6502 samples IRQ during the final opcode prefetch. CLI and
    // PLP expose a newly-cleared I flag only *after* that sampling point, so
    // an IRQ that was already pending is inhibited for exactly one following
    // instruction.  Preserve that transistor-era edge case without making
    // the whole core bus-cycle driven.
    const bool inhibitIRQThisInstruction = irq_inhibit_one_;
    irq_inhibit_one_ = false;
    if (irq_line_ && !flag(I) && !inhibitIRQThisInstruction) {
        const int c = serviceIRQ();
        total_cycles_ += c;
        return c;
    }

    const u8 op = fetch8();
    last_opcode_ = op;
    bool cross = false;
    u16 a = 0;
    u8 v = 0;
    int c = 0;

    switch (op) {
        // 0x00
        case 0x00: { ++pc_; push(static_cast<u8>(pc_ >> 8)); push(static_cast<u8>(pc_)); push(static_cast<u8>(p_ | B | U)); setFlag(I,true); pc_=read16(0xfffe); c=7; break; }
        case 0x01: opORA(rd(indx())); c=6; break;
        case 0x05: opORA(rd(zp())); c=3; break;
        case 0x06: a=zp(); v=rd(a); wr(a,v); v=opASL(v); wr(a,v); c=5; break;
        case 0x08: push(static_cast<u8>(p_ | B | U)); c=3; break;
        case 0x09: opORA(fetch8()); c=2; break;
        case 0x0a: a_=opASL(a_); c=2; break;
        case 0x0d: opORA(rd(abs())); c=4; break;
        case 0x0e: a=abs(); v=rd(a); wr(a,v); v=opASL(v); wr(a,v); c=6; break;

        // 0x10
        case 0x10: c=branch(!flag(N)); break;
        case 0x11: a=indy(cross); opORA(rd(a)); c=5+(cross?1:0); break;
        case 0x15: opORA(rd(zpx())); c=4; break;
        case 0x16: a=zpx(); v=rd(a); wr(a,v); v=opASL(v); wr(a,v); c=6; break;
        case 0x18: setFlag(C,false); c=2; break;
        case 0x19: a=absy(cross); opORA(rd(a)); c=4+(cross?1:0); break;
        case 0x1d: a=absx(cross); opORA(rd(a)); c=4+(cross?1:0); break;
        case 0x1e: a=absx(cross); v=rd(a); wr(a,v); v=opASL(v); wr(a,v); c=7; break;

        // 0x20
        case 0x20: { const u16 t=fetch16(); const u16 ret=static_cast<u16>(pc_-1); push(static_cast<u8>(ret>>8)); push(static_cast<u8>(ret)); pc_=t; c=6; break; }
        case 0x21: opAND(rd(indx())); c=6; break;
        case 0x24: v=rd(zp()); setFlag(Z,(a_&v)==0); setFlag(V,(v&0x40)!=0); setFlag(N,(v&0x80)!=0); c=3; break;
        case 0x25: opAND(rd(zp())); c=3; break;
        case 0x26: a=zp(); v=rd(a); wr(a,v); v=opROL(v); wr(a,v); c=5; break;
        case 0x28: {
            const bool oldI = flag(I);
            p_=static_cast<u8>((pull() & ~B) | U);
            if (oldI && !flag(I)) irq_inhibit_one_ = true;
            c=4;
            break;
        }
        case 0x29: opAND(fetch8()); c=2; break;
        case 0x2a: a_=opROL(a_); c=2; break;
        case 0x2c: v=rd(abs()); setFlag(Z,(a_&v)==0); setFlag(V,(v&0x40)!=0); setFlag(N,(v&0x80)!=0); c=4; break;
        case 0x2d: opAND(rd(abs())); c=4; break;
        case 0x2e: a=abs(); v=rd(a); wr(a,v); v=opROL(v); wr(a,v); c=6; break;

        // 0x30
        case 0x30: c=branch(flag(N)); break;
        case 0x31: a=indy(cross); opAND(rd(a)); c=5+(cross?1:0); break;
        case 0x35: opAND(rd(zpx())); c=4; break;
        case 0x36: a=zpx(); v=rd(a); wr(a,v); v=opROL(v); wr(a,v); c=6; break;
        case 0x38: setFlag(C,true); c=2; break;
        case 0x39: a=absy(cross); opAND(rd(a)); c=4+(cross?1:0); break;
        case 0x3d: a=absx(cross); opAND(rd(a)); c=4+(cross?1:0); break;
        case 0x3e: a=absx(cross); v=rd(a); wr(a,v); v=opROL(v); wr(a,v); c=7; break;

        // 0x40
        case 0x40: p_=static_cast<u8>((pull() & ~B) | U); { const u8 lo=pull(); const u8 hi=pull(); pc_=static_cast<u16>(lo | (static_cast<u16>(hi)<<8)); } c=6; break;
        case 0x41: opEOR(rd(indx())); c=6; break;
        case 0x45: opEOR(rd(zp())); c=3; break;
        case 0x46: a=zp(); v=rd(a); wr(a,v); v=opLSR(v); wr(a,v); c=5; break;
        case 0x48: push(a_); c=3; break;
        case 0x49: opEOR(fetch8()); c=2; break;
        case 0x4a: a_=opLSR(a_); c=2; break;
        case 0x4c: pc_=fetch16(); c=3; break;
        case 0x4d: opEOR(rd(abs())); c=4; break;
        case 0x4e: a=abs(); v=rd(a); wr(a,v); v=opLSR(v); wr(a,v); c=6; break;

        // 0x50
        case 0x50: c=branch(!flag(V)); break;
        case 0x51: a=indy(cross); opEOR(rd(a)); c=5+(cross?1:0); break;
        case 0x55: opEOR(rd(zpx())); c=4; break;
        case 0x56: a=zpx(); v=rd(a); wr(a,v); v=opLSR(v); wr(a,v); c=6; break;
        case 0x58: {
            const bool oldI = flag(I);
            setFlag(I,false);
            if (oldI) irq_inhibit_one_ = true;
            c=2;
            break;
        }
        case 0x59: a=absy(cross); opEOR(rd(a)); c=4+(cross?1:0); break;
        case 0x5d: a=absx(cross); opEOR(rd(a)); c=4+(cross?1:0); break;
        case 0x5e: a=absx(cross); v=rd(a); wr(a,v); v=opLSR(v); wr(a,v); c=7; break;

        // 0x60
        case 0x60: { const u8 lo=pull(); const u8 hi=pull(); pc_=static_cast<u16>((lo | (static_cast<u16>(hi)<<8)) + 1); c=6; break; }
        case 0x61: opADC(rd(indx())); c=6; break;
        case 0x65: opADC(rd(zp())); c=3; break;
        case 0x66: a=zp(); v=rd(a); wr(a,v); v=opROR(v); wr(a,v); c=5; break;
        case 0x68: a_=pull(); setZN(a_); c=4; break;
        case 0x69: opADC(fetch8()); c=2; break;
        case 0x6a: a_=opROR(a_); c=2; break;
        case 0x6c: pc_=read16Bug(fetch16()); c=5; break;
        case 0x6d: opADC(rd(abs())); c=4; break;
        case 0x6e: a=abs(); v=rd(a); wr(a,v); v=opROR(v); wr(a,v); c=6; break;

        // 0x70
        case 0x70: c=branch(flag(V)); break;
        case 0x71: a=indy(cross); opADC(rd(a)); c=5+(cross?1:0); break;
        case 0x75: opADC(rd(zpx())); c=4; break;
        case 0x76: a=zpx(); v=rd(a); wr(a,v); v=opROR(v); wr(a,v); c=6; break;
        case 0x78: setFlag(I,true); c=2; break;
        case 0x79: a=absy(cross); opADC(rd(a)); c=4+(cross?1:0); break;
        case 0x7d: a=absx(cross); opADC(rd(a)); c=4+(cross?1:0); break;
        case 0x7e: a=absx(cross); v=rd(a); wr(a,v); v=opROR(v); wr(a,v); c=7; break;

        // 0x80
        case 0x81: wr(indx(),a_); c=6; break;
        case 0x84: wr(zp(),y_); c=3; break;
        case 0x85: wr(zp(),a_); c=3; break;
        case 0x86: wr(zp(),x_); c=3; break;
        case 0x88: --y_; setZN(y_); c=2; break;
        case 0x8a: a_=x_; setZN(a_); c=2; break;
        case 0x8c: wr(abs(),y_); c=4; break;
        case 0x8d: wr(abs(),a_); c=4; break;
        case 0x8e: wr(abs(),x_); c=4; break;

        // 0x90
        case 0x90: c=branch(!flag(C)); break;
        case 0x91: a=indy(cross); wr(a,a_); c=6; break;
        case 0x94: wr(zpx(),y_); c=4; break;
        case 0x95: wr(zpx(),a_); c=4; break;
        case 0x96: wr(zpy(),x_); c=4; break;
        case 0x98: a_=y_; setZN(a_); c=2; break;
        case 0x99: a=absy(cross); wr(a,a_); c=5; break;
        case 0x9a: sp_=x_; c=2; break;
        case 0x9d: a=absx(cross); wr(a,a_); c=5; break;

        // 0xA0
        case 0xa0: y_=fetch8(); setZN(y_); c=2; break;
        case 0xa1: a_=rd(indx()); setZN(a_); c=6; break;
        case 0xa2: x_=fetch8(); setZN(x_); c=2; break;
        case 0xa4: y_=rd(zp()); setZN(y_); c=3; break;
        case 0xa5: a_=rd(zp()); setZN(a_); c=3; break;
        case 0xa6: x_=rd(zp()); setZN(x_); c=3; break;
        case 0xa8: y_=a_; setZN(y_); c=2; break;
        case 0xa9: a_=fetch8(); setZN(a_); c=2; break;
        case 0xaa: x_=a_; setZN(x_); c=2; break;
        case 0xac: y_=rd(abs()); setZN(y_); c=4; break;
        case 0xad: a_=rd(abs()); setZN(a_); c=4; break;
        case 0xae: x_=rd(abs()); setZN(x_); c=4; break;

        // 0xB0
        case 0xb0: c=branch(flag(C)); break;
        case 0xb1: a=indy(cross); a_=rd(a); setZN(a_); c=5+(cross?1:0); break;
        case 0xb4: y_=rd(zpx()); setZN(y_); c=4; break;
        case 0xb5: a_=rd(zpx()); setZN(a_); c=4; break;
        case 0xb6: x_=rd(zpy()); setZN(x_); c=4; break;
        case 0xb8: setFlag(V,false); c=2; break;
        case 0xb9: a=absy(cross); a_=rd(a); setZN(a_); c=4+(cross?1:0); break;
        case 0xba: x_=sp_; setZN(x_); c=2; break;
        case 0xbc: a=absx(cross); y_=rd(a); setZN(y_); c=4+(cross?1:0); break;
        case 0xbd: a=absx(cross); a_=rd(a); setZN(a_); c=4+(cross?1:0); break;
        case 0xbe: a=absy(cross); x_=rd(a); setZN(x_); c=4+(cross?1:0); break;

        // 0xC0
        case 0xc0: opCMP(y_,fetch8()); c=2; break;
        case 0xc1: opCMP(a_,rd(indx())); c=6; break;
        case 0xc4: opCMP(y_,rd(zp())); c=3; break;
        case 0xc5: opCMP(a_,rd(zp())); c=3; break;
        case 0xc6: a=zp(); v=rd(a); wr(a,v); v=opDEC(v); wr(a,v); c=5; break;
        case 0xc8: ++y_; setZN(y_); c=2; break;
        case 0xc9: opCMP(a_,fetch8()); c=2; break;
        case 0xca: --x_; setZN(x_); c=2; break;
        case 0xcc: opCMP(y_,rd(abs())); c=4; break;
        case 0xcd: opCMP(a_,rd(abs())); c=4; break;
        case 0xce: a=abs(); v=rd(a); wr(a,v); v=opDEC(v); wr(a,v); c=6; break;

        // 0xD0
        case 0xd0: c=branch(!flag(Z)); break;
        case 0xd1: a=indy(cross); opCMP(a_,rd(a)); c=5+(cross?1:0); break;
        case 0xd5: opCMP(a_,rd(zpx())); c=4; break;
        case 0xd6: a=zpx(); v=rd(a); wr(a,v); v=opDEC(v); wr(a,v); c=6; break;
        case 0xd8: setFlag(D,false); c=2; break;
        case 0xd9: a=absy(cross); opCMP(a_,rd(a)); c=4+(cross?1:0); break;
        case 0xdd: a=absx(cross); opCMP(a_,rd(a)); c=4+(cross?1:0); break;
        case 0xde: a=absx(cross); v=rd(a); wr(a,v); v=opDEC(v); wr(a,v); c=7; break;

        // 0xE0
        case 0xe0: opCMP(x_,fetch8()); c=2; break;
        case 0xe1: opSBC(rd(indx())); c=6; break;
        case 0xe4: opCMP(x_,rd(zp())); c=3; break;
        case 0xe5: opSBC(rd(zp())); c=3; break;
        case 0xe6: a=zp(); v=rd(a); wr(a,v); v=opINC(v); wr(a,v); c=5; break;
        case 0xe8: ++x_; setZN(x_); c=2; break;
        case 0xe9: case 0xeb: opSBC(fetch8()); c=2; break;
        case 0xea: c=2; break;
        case 0xec: opCMP(x_,rd(abs())); c=4; break;
        case 0xed: opSBC(rd(abs())); c=4; break;
        case 0xee: a=abs(); v=rd(a); wr(a,v); v=opINC(v); wr(a,v); c=6; break;

        // 0xF0
        case 0xf0: c=branch(flag(Z)); break;
        case 0xf1: a=indy(cross); opSBC(rd(a)); c=5+(cross?1:0); break;
        case 0xf5: opSBC(rd(zpx())); c=4; break;
        case 0xf6: a=zpx(); v=rd(a); wr(a,v); v=opINC(v); wr(a,v); c=6; break;
        case 0xf8: setFlag(D,true); c=2; break;
        case 0xf9: a=absy(cross); opSBC(rd(a)); c=4+(cross?1:0); break;
        case 0xfd: a=absx(cross); opSBC(rd(a)); c=4+(cross?1:0); break;
        case 0xfe: a=absx(cross); v=rd(a); wr(a,v); v=opINC(v); wr(a,v); c=7; break;

        default: c=illegalNOP(op); break;
    }

    total_cycles_ += static_cast<u64>(c);
    return c;
}

} // namespace board_spectar
