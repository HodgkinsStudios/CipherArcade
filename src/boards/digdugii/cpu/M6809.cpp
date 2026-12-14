// Created by Jacob Hodgkins

#include "M6809.h"
#include <algorithm>

namespace board_digdugii {

M6809::M6809(M6809Bus& bus)
    : bus_(bus), pc_(0), x_(0), y_(0), u_(0), s_(0), a_(0), b_(0), dp_(0), cc_(0),
      irq_(false), firq_(false), nmi_pending_(false), nmi_armed_(false), sync_(false), cwai_(false), cycles_(0), illegal_opcodes_(0), indexed_extra_(0) {}

void M6809::reset() {
    // Deterministic cold reset for the emulator as a whole.  Real MC6809 RESET
    // does not define all general registers, but starting them at zero makes a
    // fresh application reset reproducible without changing software-visible
    // RESET-line behavior used by the arcade board.
    a_ = b_ = dp_ = 0;
    x_ = y_ = u_ = s_ = 0;
    cc_ = 0;
    cycles_ = 0;
    illegal_opcodes_ = 0;
    lineReset();
}

void M6809::lineReset() {
    // Motorola/MAME-compatible RESET semantics: DP becomes zero, IRQ/FIRQ are
    // masked and execution restarts from FFFE.  General registers are not
    // forcibly cleared by the RESET line.
    dp_ = 0;
    cc_ |= (I | F);
    irq_ = firq_ = nmi_pending_ = false;
    nmi_armed_ = false;
    sync_ = cwai_ = false;
    indexed_extra_ = 0;
    pc_ = r16(0xfffe);
}

M6809::State M6809::state() const {
    State st;
    st.pc=pc_; st.x=x_; st.y=y_; st.u=u_; st.s=s_; st.a=a_; st.b=b_; st.dp=dp_; st.cc=cc_;
    st.sync=sync_; st.cwai=cwai_; st.cycles=cycles_; st.illegalOpcodes=illegal_opcodes_;
    return st;
}

void M6809::setNZ8(u8 v) {
    cc_ &= static_cast<u8>(~(N|Z));
    if (v & 0x80) cc_ |= N;
    if (v == 0) cc_ |= Z;
}
void M6809::setNZ16(u16 v) {
    cc_ &= static_cast<u8>(~(N|Z));
    if (v & 0x8000) cc_ |= N;
    if (v == 0) cc_ |= Z;
}
void M6809::setLogic8(u8 v) { cc_ &= static_cast<u8>(~V); setNZ8(v); }
void M6809::setLogic16(u16 v) { cc_ &= static_cast<u8>(~V); setNZ16(v); }

u8 M6809::add8(u8 lhs, u8 rhs, u8 carry, bool half) {
    const u16 sum = static_cast<u16>(lhs) + static_cast<u16>(rhs) + carry;
    const int signedSum = static_cast<int>(static_cast<s8>(lhs)) +
                          static_cast<int>(static_cast<s8>(rhs)) + carry;
    const u8 r = static_cast<u8>(sum);
    cc_ &= static_cast<u8>(~(N|Z|V|C|(half?H:0)));
    if (r & 0x80) cc_ |= N;
    if (r == 0) cc_ |= Z;
    if (signedSum < -128 || signedSum > 127) cc_ |= V;
    if (sum & 0x100) cc_ |= C;
    if (half && (((lhs & 0x0f) + (rhs & 0x0f) + carry) & 0x10)) cc_ |= H;
    return r;
}

u8 M6809::sub8(u8 lhs, u8 rhs, u8 borrow) {
    const u16 rr = static_cast<u16>(rhs) + borrow;
    const int signedDiff = static_cast<int>(static_cast<s8>(lhs)) -
                           static_cast<int>(static_cast<s8>(rhs)) - borrow;
    const u8 r = static_cast<u8>(static_cast<u16>(lhs) - rr);
    cc_ &= static_cast<u8>(~(N|Z|V|C));
    if (r & 0x80) cc_ |= N;
    if (r == 0) cc_ |= Z;
    if (signedDiff < -128 || signedDiff > 127) cc_ |= V;
    if (rr > lhs) cc_ |= C;
    return r;
}

u16 M6809::add16(u16 lhs, u16 rhs) {
    const u32 sum = static_cast<u32>(lhs) + rhs;
    const u16 r = static_cast<u16>(sum);
    cc_ &= static_cast<u8>(~(N|Z|V|C));
    if (r & 0x8000) cc_ |= N;
    if (!r) cc_ |= Z;
    if ((~(lhs ^ rhs) & (lhs ^ r) & 0x8000) != 0) cc_ |= V;
    if (sum & 0x10000) cc_ |= C;
    return r;
}

u16 M6809::sub16(u16 lhs, u16 rhs) {
    const u16 r = static_cast<u16>(lhs - rhs);
    cc_ &= static_cast<u8>(~(N|Z|V|C));
    if (r & 0x8000) cc_ |= N;
    if (!r) cc_ |= Z;
    if (((lhs ^ rhs) & (lhs ^ r) & 0x8000) != 0) cc_ |= V;
    if (rhs > lhs) cc_ |= C;
    return r;
}

u16 M6809::direct() { return static_cast<u16>((static_cast<u16>(dp_) << 8) | fetch8()); }
u16 M6809::extended() { return fetch16(); }

u16& M6809::indexRegister(int code) {
    switch (code & 3) {
        case 0: return x_;
        case 1: return y_;
        case 2: return u_;
        default:return s_;
    }
}

u16 M6809::indexed() {
    const u8 pb = fetch8();
    indexed_extra_ = 0;
    u16 ea = 0;
    if ((pb & 0x80) == 0) {
        s8 off = static_cast<s8>(pb & 0x1f);
        if (off & 0x10) off = static_cast<s8>(off | static_cast<s8>(0xe0));
        ea = static_cast<u16>(indexRegister((pb >> 5) & 3) + off);
        indexed_extra_ = 1;
        return ea;
    }

    u16& r = indexRegister((pb >> 5) & 3);
    const bool indirect = (pb & 0x10) != 0;
    const u8 mode = pb & 0x0f;
    switch (mode) {
        case 0x0: ea = r; r = static_cast<u16>(r + 1); indexed_extra_=2; break;
        case 0x1: ea = r; r = static_cast<u16>(r + 2); indexed_extra_=3; break;
        case 0x2: r = static_cast<u16>(r - 1); ea = r; indexed_extra_=2; break;
        case 0x3: r = static_cast<u16>(r - 2); ea = r; indexed_extra_=3; break;
        case 0x4: ea = r; indexed_extra_=0; break;
        case 0x5: ea = static_cast<u16>(r + static_cast<s8>(b_)); indexed_extra_=1; break;
        case 0x6: ea = static_cast<u16>(r + static_cast<s8>(a_)); indexed_extra_=1; break;
        case 0x7: ea = 0; indexed_extra_=0; break;
        case 0x8: ea = static_cast<u16>(r + static_cast<s8>(fetch8())); indexed_extra_=1; break;
        case 0x9: ea = static_cast<u16>(r + static_cast<s16>(fetch16())); indexed_extra_=4; break;
        case 0xa: ea = 0; indexed_extra_=0; break;
        case 0xb: ea = static_cast<u16>(r + static_cast<s16>(d())); indexed_extra_=4; break;
        case 0xc: { const s8 o=static_cast<s8>(fetch8()); ea=static_cast<u16>(pc_+o); indexed_extra_=1; break; }
        case 0xd: { const s16 o=static_cast<s16>(fetch16()); ea=static_cast<u16>(pc_+o); indexed_extra_=5; break; }
        case 0xe: ea = 0; indexed_extra_=0; break;
        case 0xf: ea = fetch16(); indexed_extra_=2; break;
    }
    if (indirect) { ea = r16(ea); indexed_extra_ += 3; }
    return ea;
}

bool M6809::condition(int code) const {
    const bool c=(cc_&C)!=0, z=(cc_&Z)!=0, v=(cc_&V)!=0, n=(cc_&N)!=0;
    switch (code & 0xf) {
        case 0x0: return true;
        case 0x1: return false;
        case 0x2: return !c && !z;
        case 0x3: return c || z;
        case 0x4: return !c;
        case 0x5: return c;
        case 0x6: return !z;
        case 0x7: return z;
        case 0x8: return !v;
        case 0x9: return v;
        case 0xa: return !n;
        case 0xb: return n;
        case 0xc: return n == v;
        case 0xd: return n != v;
        case 0xe: return !z && (n == v);
        default: return z || (n != v);
    }
}

int M6809::enterIRQ(bool firq, u16 vector) {
    int cyc = firq ? 10 : 19;
    if (!cwai_) {
        if (firq) {
            cc_ &= static_cast<u8>(~E);
            pushS16(pc_);
            pushS8(cc_);
        } else {
            cc_ |= E;
            pushS16(pc_); pushS16(u_); pushS16(y_); pushS16(x_);
            pushS8(dp_); pushS8(b_); pushS8(a_); pushS8(cc_);
        }
    } else {
        cyc = 7;
        cwai_ = false;
    }
    if (firq) cc_ |= F;
    cc_ |= I;
    pc_ = r16(vector);
    sync_ = false;
    return cyc;
}

int M6809::enterNMI() {
    int cyc = 19;
    if (!cwai_) {
        cc_ |= E;
        pushS16(pc_); pushS16(u_); pushS16(y_); pushS16(x_);
        pushS8(dp_); pushS8(b_); pushS8(a_); pushS8(cc_);
    } else {
        cyc = 7;
        cwai_ = false;
    }
    cc_ |= (I | F);
    pc_ = r16(0xfffc);
    sync_ = false;
    return cyc;
}

int M6809::illegalOpcode(u8, int) {
    ++illegal_opcodes_;
    // The NMOS 6809 has no architected illegal-opcode exception.  Dig Dug II
    // never relies on undocumented opcodes, so keep deterministic two-cycle
    // benign behavior while exposing a diagnostic counter.
    return 2;
}

int M6809::serviceInterrupts() {
    if (nmi_pending_) {
        nmi_pending_ = false;
        return enterNMI();
    }
    if (firq_ && !(cc_ & F)) return enterIRQ(true, 0xfff6);
    if (irq_ && !(cc_ & I)) return enterIRQ(false, 0xfff8);
    return 0;
}

int M6809::enterSWI(u16 vector, bool setMasks) {
    cc_ |= E;
    pushS16(pc_); pushS16(u_); pushS16(y_); pushS16(x_);
    pushS8(dp_); pushS8(b_); pushS8(a_); pushS8(cc_);
    if (setMasks) cc_ |= (I|F);
    pc_ = r16(vector);
    return 19;
}

int M6809::step() {
    // A CPU halted in SYNC first spends the hardware wake-up cycle when any
    // interrupt request arrives.  An unmasked request is serviced on the next
    // instruction boundary; a masked request simply resumes execution there.
    // This ordering matches the real/MAME SYNC loop rather than vectoring one
    // cycle too early.
    if (sync_) {
        if (irq_ || firq_ || nmi_pending_) {
            sync_ = false;
            cycles_ += 1;
            return 1;
        }
        cycles_ += 4;
        return 4;
    }

    const int intr = serviceInterrupts();
    if (intr) { cycles_ += intr; return intr; }

    if (cwai_) { cycles_ += 4; return 4; }

    const u8 op = fetch8();
    int c = 0;
    if (op == 0x10) c = executePage2(fetch8());
    else if (op == 0x11) c = executePage3(fetch8());
    else c = executePage1(op);
    if (c <= 0) c = 1;
    cycles_ += static_cast<u64>(c);
    return c;
}

int M6809::unaryAccumulator(u8 low, u8& reg) {
    u8 old = reg, r = old;
    switch (low) {
        case 0x0: // NEG
            r = static_cast<u8>(0 - old); cc_ &= static_cast<u8>(~(N|Z|V|C)); setNZ8(r);
            if (old == 0x80) cc_ |= V;
            if (old != 0) cc_ |= C;
            reg=r; return 2;
        case 0x3: // COM
            r = static_cast<u8>(~old); cc_ &= static_cast<u8>(~(N|Z|V)); setNZ8(r); cc_|=C; reg=r; return 2;
        case 0x4: { // LSR - V is unaffected on the NMOS 6809
            const bool c=old&1; r=old>>1; cc_&=static_cast<u8>(~(N|Z|C)); if(!r)cc_|=Z; if(c)cc_|=C; reg=r; return 2; }
        case 0x6: { const bool oc=cc_&C,c=old&1; r=static_cast<u8>((old>>1)|(oc?0x80:0)); cc_&=static_cast<u8>(~(N|Z|C)); setNZ8(r); if(c)cc_|=C; reg=r; return 2; }
        case 0x7: { const bool c=old&1; r=static_cast<u8>((old>>1)|(old&0x80)); cc_&=static_cast<u8>(~(N|Z|C)); setNZ8(r); if(c)cc_|=C; reg=r; return 2; }
        case 0x8: { const bool c=old&0x80; r=static_cast<u8>(old<<1); cc_&=static_cast<u8>(~(N|Z|V|C)); setNZ8(r); if(c)cc_|=C; if(((cc_&N)!=0)!=c)cc_|=V; reg=r; return 2; }
        case 0x9: { const bool oc=cc_&C,c=old&0x80; r=static_cast<u8>((old<<1)|(oc?1:0)); cc_&=static_cast<u8>(~(N|Z|V|C)); setNZ8(r); if(c)cc_|=C; if(((cc_&N)!=0)!=c)cc_|=V; reg=r; return 2; }
        case 0xa: r=static_cast<u8>(old-1); cc_&=static_cast<u8>(~(N|Z|V)); setNZ8(r); if(r==0x7f)cc_|=V; reg=r; return 2;
        case 0xc: r=static_cast<u8>(old+1); cc_&=static_cast<u8>(~(N|Z|V)); setNZ8(r); if(r==0x80)cc_|=V; reg=r; return 2;
        case 0xd: cc_&=static_cast<u8>(~(N|Z|V)); setNZ8(old); return 2;
        case 0xf: reg=0; cc_&=static_cast<u8>(~(N|V|C)); cc_|=Z; return 2;
        default: return 2;
    }
}

int M6809::unaryMemory(u8 low, u16 ea) {
    if (low == 0xe) { pc_=ea; return 0; }
    u8 v=r8(ea), r=v;
    int c = 0;
    switch (low) {
        case 0x0: r=static_cast<u8>(0-v); cc_&=static_cast<u8>(~(N|Z|V|C)); setNZ8(r); if(v==0x80)cc_|=V; if(v)cc_|=C; w8(ea,r); break;
        case 0x3: r=static_cast<u8>(~v); cc_&=static_cast<u8>(~(N|Z|V)); setNZ8(r); cc_|=C; w8(ea,r); break;
        case 0x4: {bool cy=v&1; r=v>>1;cc_&=static_cast<u8>(~(N|Z|C));if(!r)cc_|=Z;if(cy)cc_|=C;w8(ea,r);break;}
        case 0x6: {bool oc=cc_&C,cy=v&1;r=static_cast<u8>((v>>1)|(oc?0x80:0));cc_&=static_cast<u8>(~(N|Z|C));setNZ8(r);if(cy)cc_|=C;w8(ea,r);break;}
        case 0x7: {bool cy=v&1;r=static_cast<u8>((v>>1)|(v&0x80));cc_&=static_cast<u8>(~(N|Z|C));setNZ8(r);if(cy)cc_|=C;w8(ea,r);break;}
        case 0x8: {bool cy=v&0x80;r=static_cast<u8>(v<<1);cc_&=static_cast<u8>(~(N|Z|V|C));setNZ8(r);if(cy)cc_|=C;if(((cc_&N)!=0)!=cy)cc_|=V;w8(ea,r);break;}
        case 0x9: {bool oc=cc_&C,cy=v&0x80;r=static_cast<u8>((v<<1)|(oc?1:0));cc_&=static_cast<u8>(~(N|Z|V|C));setNZ8(r);if(cy)cc_|=C;if(((cc_&N)!=0)!=cy)cc_|=V;w8(ea,r);break;}
        case 0xa: r=static_cast<u8>(v-1);cc_&=static_cast<u8>(~(N|Z|V));setNZ8(r);if(r==0x7f)cc_|=V;w8(ea,r);break;
        case 0xc: r=static_cast<u8>(v+1);cc_&=static_cast<u8>(~(N|Z|V));setNZ8(r);if(r==0x80)cc_|=V;w8(ea,r);break;
        case 0xd: cc_&=static_cast<u8>(~(N|Z|V));setNZ8(v);break;
        case 0xf: cc_&=static_cast<u8>(~(N|V|C));cc_|=Z;w8(ea,0);break;
        default: break;
    }
    return c;
}

u8 M6809::readOperand8(int mode, u16& ea) {
    switch(mode) {
        case 0: ea=pc_; return fetch8();
        case 1: ea=direct(); return r8(ea);
        case 2: ea=indexed(); return r8(ea);
        default:ea=extended(); return r8(ea);
    }
}
u16 M6809::readOperand16(int mode, u16& ea) {
    switch(mode) {
        case 0: ea=pc_; return fetch16();
        case 1: ea=direct(); return r16(ea);
        case 2: ea=indexed(); return r16(ea);
        default:ea=extended(); return r16(ea);
    }
}
int M6809::modeCycles8(int mode) const { return mode==0?2:(mode==1?4:(mode==2?4+indexed_extra_:5)); }
int M6809::modeCycles16(int mode) const { return mode==0?3:(mode==1?5:(mode==2?5+indexed_extra_:6)); }

void M6809::opDAA() {
    u8 corr=0; bool carry=(cc_&C)!=0;
    if ((a_&0x0f)>9 || (cc_&H)) corr|=0x06;
    if (a_>0x99 || carry) { corr|=0x60; carry=true; }
    const u16 rr=static_cast<u16>(a_)+corr; a_=static_cast<u8>(rr);
    cc_&=static_cast<u8>(~(N|Z|V|C)); setNZ8(a_); if(carry||rr>0xff)cc_|=C;
}

void M6809::opEXG(bool transferOnly) {
    const u8 pb=fetch8();
    const int src=(pb>>4)&0xf, dst=pb&0xf;
    auto readTfrExg816=[&](int c)->u16 {
        switch(c){
            case 0:return d(); case 1:return x_; case 2:return y_; case 3:return u_; case 4:return s_; case 5:return pc_;
            case 8:return static_cast<u16>(0xff00u|a_); case 9:return static_cast<u16>(0xff00u|b_);
            case 10:return static_cast<u16>((static_cast<u16>(cc_)<<8)|cc_);
            case 11:return static_cast<u16>((static_cast<u16>(dp_)<<8)|dp_);
            default:return 0xffff;
        }
    };
    auto readExg168=[&](int c)->u16 {
        switch(c){
            case 0:return d(); case 1:return x_; case 2:return y_; case 3:return u_; case 4:return s_; case 5:return pc_;
            case 8:return static_cast<u16>(0xff00u|a_); case 9:return static_cast<u16>(0xff00u|b_);
            case 10:return static_cast<u16>(0xff00u|cc_); case 11:return static_cast<u16>(0xff00u|dp_);
            default:return 0xffff;
        }
    };
    auto put=[&](int c,u16 v){
        switch(c){case 0:setD(v);break;case 1:x_=v;break;case 2:y_=v;break;case 3:u_=v;break;case 4:s_=v;break;case 5:pc_=v;break;case 8:a_=static_cast<u8>(v);break;case 9:b_=static_cast<u8>(v);break;case 10:cc_=static_cast<u8>(v);break;case 11:dp_=static_cast<u8>(v);break;default:break;}
    };

    if(transferOnly){
        put(dst,readTfrExg816(src));
        if(dst==4)nmi_armed_=true;
        return;
    }

    // NMOS 6809 undocumented mixed-width exchange behavior depends on whether
    // the source operand is an 8-bit or 16-bit register.
    const bool source8=(pb&0x80)!=0;
    const u16 reg1=source8?readTfrExg816(src):readExg168(src);
    const u16 reg2=source8?readTfrExg816(dst):readExg168(dst);
    put(dst,reg1);
    put(src,reg2);
}
int M6809::opPushPull(bool systemStack, bool pull) {
    const u8 mask=fetch8(); int bytes=0;
    if (!pull) {
        if (systemStack) {
            if(mask&0x80){pushS16(pc_);bytes+=2;} if(mask&0x40){pushS16(u_);bytes+=2;} if(mask&0x20){pushS16(y_);bytes+=2;} if(mask&0x10){pushS16(x_);bytes+=2;}
            if(mask&0x08){pushS8(dp_);bytes++;} if(mask&0x04){pushS8(b_);bytes++;} if(mask&0x02){pushS8(a_);bytes++;} if(mask&0x01){pushS8(cc_);bytes++;}
        } else {
            if(mask&0x80){pushU16(pc_);bytes+=2;} if(mask&0x40){pushU16(s_);bytes+=2;} if(mask&0x20){pushU16(y_);bytes+=2;} if(mask&0x10){pushU16(x_);bytes+=2;}
            if(mask&0x08){pushU8(dp_);bytes++;} if(mask&0x04){pushU8(b_);bytes++;} if(mask&0x02){pushU8(a_);bytes++;} if(mask&0x01){pushU8(cc_);bytes++;}
        }
    } else {
        if (systemStack) {
            if(mask&0x01){cc_=pullS8();bytes++;} if(mask&0x02){a_=pullS8();bytes++;} if(mask&0x04){b_=pullS8();bytes++;} if(mask&0x08){dp_=pullS8();bytes++;}
            if(mask&0x10){x_=pullS16();bytes+=2;} if(mask&0x20){y_=pullS16();bytes+=2;} if(mask&0x40){u_=pullS16();bytes+=2;} if(mask&0x80){pc_=pullS16();bytes+=2;}
        } else {
            if(mask&0x01){cc_=pullU8();bytes++;} if(mask&0x02){a_=pullU8();bytes++;} if(mask&0x04){b_=pullU8();bytes++;} if(mask&0x08){dp_=pullU8();bytes++;}
            if(mask&0x10){x_=pullU16();bytes+=2;} if(mask&0x20){y_=pullU16();bytes+=2;} if(mask&0x40){s_=pullU16();bytes+=2;} if(mask&0x80){pc_=pullU16();bytes+=2;}
        }
    }
    return 5+bytes;
}

int M6809::executePage1(u8 op) {
    // Direct unary group.
    if ((op & 0xf0) == 0x00 && op != 0x00 + 0x01 && op != 0x02 && op != 0x05 && op != 0x0b) {
        const u8 low=op&0xf;
        if (low==0xe) { pc_=direct(); return 3; }
        if (low==0x0||low==0x3||low==0x4||low==0x6||low==0x7||low==0x8||low==0x9||low==0xa||low==0xc||low==0xd||low==0xf) { u16 ea=direct(); unaryMemory(low,ea); return 6; }
    }

    switch(op) {
        case 0x12: return 2; // NOP
        case 0x13: sync_=true; return 4;
        case 0x16: { s16 o=static_cast<s16>(fetch16()); pc_=static_cast<u16>(pc_+o); return 5; }
        case 0x17: { s16 o=static_cast<s16>(fetch16()); pushS16(pc_); pc_=static_cast<u16>(pc_+o); return 9; }
        case 0x19: opDAA(); return 2;
        case 0x1a: cc_|=fetch8(); return 3;
        case 0x1c: cc_&=fetch8(); return 3;
        case 0x1d: a_=(b_&0x80)?0xff:0x00; cc_&=static_cast<u8>(~(N|Z)); setNZ16(d()); return 2; // SEX preserves V
        case 0x1e: opEXG(false); return 8;
        case 0x1f: opEXG(true); return 6;
        case 0x30: {u16 ea=indexed();x_=ea;cc_&=static_cast<u8>(~Z);if(!x_)cc_|=Z;return 4+indexed_extra_;}
        case 0x31: {u16 ea=indexed();y_=ea;cc_&=static_cast<u8>(~Z);if(!y_)cc_|=Z;return 4+indexed_extra_;}
        case 0x32: {u16 ea=indexed();s_=ea;nmi_armed_=true;return 4+indexed_extra_;}
        case 0x33: {u16 ea=indexed();u_=ea;return 4+indexed_extra_;}
        case 0x34: return opPushPull(true,false);
        case 0x35: return opPushPull(true,true);
        case 0x36: return opPushPull(false,false);
        case 0x37: return opPushPull(false,true);
        case 0x39: pc_=pullS16(); return 5;
        case 0x3a: x_=static_cast<u16>(x_+b_); return 3;
        case 0x3b: { cc_=pullS8(); int cyc=6; if(cc_&E){a_=pullS8();b_=pullS8();dp_=pullS8();x_=pullS16();y_=pullS16();u_=pullS16();pc_=pullS16();cyc=15;}else pc_=pullS16(); return cyc; }
        case 0x3c: { cc_ &= fetch8(); cc_|=E; pushS16(pc_);pushS16(u_);pushS16(y_);pushS16(x_);pushS8(dp_);pushS8(b_);pushS8(a_);pushS8(cc_);cwai_=true;return 20; }
        case 0x3d: {u16 r=static_cast<u16>(a_)*b_;setD(r);cc_&=static_cast<u8>(~(Z|C));if(!r)cc_|=Z;if(r&0x80)cc_|=C;return 11;}
        case 0x3f: return enterSWI(0xfffa,true);
        default: break;
    }

    if ((op & 0xf0)==0x20) {
        const s8 off=static_cast<s8>(fetch8()); if(condition(op&0xf))pc_=static_cast<u16>(pc_+off); return 3;
    }
    if ((op & 0xf0)==0x40) {
        const u8 low=op&0xf;
        if(low==0||low==3||low==4||low==6||low==7||low==8||low==9||low==0xa||low==0xc||low==0xd||low==0xf)return unaryAccumulator(low,a_);
        return illegalOpcode(op);
    }
    if ((op & 0xf0)==0x50) {
        const u8 low=op&0xf;
        if(low==0||low==3||low==4||low==6||low==7||low==8||low==9||low==0xa||low==0xc||low==0xd||low==0xf)return unaryAccumulator(low,b_);
        return illegalOpcode(op);
    }
    if ((op & 0xf0)==0x60) {
        const u8 low=op&0xf;
        if(!(low==0||low==3||low==4||low==6||low==7||low==8||low==9||low==0xa||low==0xc||low==0xd||low==0xe||low==0xf))return illegalOpcode(op);
        u16 ea=indexed(); if(low==0xe){pc_=ea;return 3+indexed_extra_;} unaryMemory(low,ea);return 6+indexed_extra_;
    }
    if ((op & 0xf0)==0x70) {
        const u8 low=op&0xf;
        if(!(low==0||low==3||low==4||low==6||low==7||low==8||low==9||low==0xa||low==0xc||low==0xd||low==0xe||low==0xf))return illegalOpcode(op);
        u16 ea=extended(); if(low==0xe){pc_=ea;return 4;} unaryMemory(low,ea);return 7;
    }

    if (op >= 0x80) {
        const int mode=((op>>4)&3); // 8/C=0, 9/D=1, A/E=2, B/F=3
        const bool groupB=(op&0x40)!=0;
        const u8 low=op&0xf;
        u16 ea=0;
        if (!groupB) {
            switch(low) {
                case 0x0:{u8 v=readOperand8(mode,ea);a_=sub8(a_,v,0);return modeCycles8(mode);} // SUBA
                case 0x1:{u8 v=readOperand8(mode,ea);sub8(a_,v,0);return modeCycles8(mode);} // CMPA
                case 0x2:{u8 v=readOperand8(mode,ea);a_=sub8(a_,v,(cc_&C)?1:0);return modeCycles8(mode);} // SBCA
                case 0x3:{u16 v=readOperand16(mode,ea);setD(sub16(d(),v));return mode==0?4:(mode==1?6:(mode==2?6+indexed_extra_:7));}
                case 0x4:{u8 v=readOperand8(mode,ea);a_&=v;setLogic8(a_);return modeCycles8(mode);}
                case 0x5:{u8 v=readOperand8(mode,ea);setLogic8(static_cast<u8>(a_&v));return modeCycles8(mode);}
                case 0x6:{u8 v=readOperand8(mode,ea);a_=v;setLogic8(a_);return modeCycles8(mode);}
                case 0x7:{if(mode==0)return illegalOpcode(op); if(mode==1)ea=direct();else if(mode==2)ea=indexed();else ea=extended();store8(ea,a_);return modeCycles8(mode);}
                case 0x8:{u8 v=readOperand8(mode,ea);a_^=v;setLogic8(a_);return modeCycles8(mode);}
                case 0x9:{u8 v=readOperand8(mode,ea);a_=add8(a_,v,(cc_&C)?1:0,true);return modeCycles8(mode);}
                case 0xa:{u8 v=readOperand8(mode,ea);a_|=v;setLogic8(a_);return modeCycles8(mode);}
                case 0xb:{u8 v=readOperand8(mode,ea);a_=add8(a_,v,0,true);return modeCycles8(mode);}
                case 0xc:{u16 v=readOperand16(mode,ea);sub16(x_,v);return mode==0?4:(mode==1?6:(mode==2?6+indexed_extra_:7));}
                case 0xd:{if(mode==0){s8 o=static_cast<s8>(fetch8());pushS16(pc_);pc_=static_cast<u16>(pc_+o);return 7;} if(mode==1)ea=direct();else if(mode==2)ea=indexed();else ea=extended();pushS16(pc_);pc_=ea;return mode==1?7:(mode==2?7+indexed_extra_:8);}
                case 0xe:{u16 v=readOperand16(mode,ea);x_=v;setLogic16(x_);return modeCycles16(mode);}
                case 0xf:{if(mode==0)return illegalOpcode(op);if(mode==1)ea=direct();else if(mode==2)ea=indexed();else ea=extended();store16(ea,x_);return modeCycles16(mode);}
            }
        } else {
            switch(low) {
                case 0x0:{u8 v=readOperand8(mode,ea);b_=sub8(b_,v,0);return modeCycles8(mode);}
                case 0x1:{u8 v=readOperand8(mode,ea);sub8(b_,v,0);return modeCycles8(mode);}
                case 0x2:{u8 v=readOperand8(mode,ea);b_=sub8(b_,v,(cc_&C)?1:0);return modeCycles8(mode);}
                case 0x3:{u16 v=readOperand16(mode,ea);setD(add16(d(),v));return mode==0?4:(mode==1?6:(mode==2?6+indexed_extra_:7));}
                case 0x4:{u8 v=readOperand8(mode,ea);b_&=v;setLogic8(b_);return modeCycles8(mode);}
                case 0x5:{u8 v=readOperand8(mode,ea);setLogic8(static_cast<u8>(b_&v));return modeCycles8(mode);}
                case 0x6:{u8 v=readOperand8(mode,ea);b_=v;setLogic8(b_);return modeCycles8(mode);}
                case 0x7:{if(mode==0)return illegalOpcode(op);if(mode==1)ea=direct();else if(mode==2)ea=indexed();else ea=extended();store8(ea,b_);return modeCycles8(mode);}
                case 0x8:{u8 v=readOperand8(mode,ea);b_^=v;setLogic8(b_);return modeCycles8(mode);}
                case 0x9:{u8 v=readOperand8(mode,ea);b_=add8(b_,v,(cc_&C)?1:0,true);return modeCycles8(mode);}
                case 0xa:{u8 v=readOperand8(mode,ea);b_|=v;setLogic8(b_);return modeCycles8(mode);}
                case 0xb:{u8 v=readOperand8(mode,ea);b_=add8(b_,v,0,true);return modeCycles8(mode);}
                case 0xc:{u16 v=readOperand16(mode,ea);setD(v);setLogic16(d());return modeCycles16(mode);}
                case 0xd:{if(mode==0)return illegalOpcode(op);if(mode==1)ea=direct();else if(mode==2)ea=indexed();else ea=extended();store16(ea,d());return modeCycles16(mode);}
                case 0xe:{u16 v=readOperand16(mode,ea);u_=v;setLogic16(u_);return modeCycles16(mode);}
                case 0xf:{if(mode==0)return illegalOpcode(op);if(mode==1)ea=direct();else if(mode==2)ea=indexed();else ea=extended();store16(ea,u_);return modeCycles16(mode);}
            }
        }
    }
    return illegalOpcode(op);
}

int M6809::executePage2(u8 op) {
    if (op>=0x21 && op<=0x2f) { const s16 off=static_cast<s16>(fetch16()); const bool take=condition(op&0xf); if(take)pc_=static_cast<u16>(pc_+off); return take?6:5; }
    if (op==0x3f) return enterSWI(0xfff4,false)+1;
    const int mode=((op>>4)&3); u16 ea=0;
    switch(op&0x0f) {
        case 0x3: // CMPD for x3
            if((op&0xf0)>=0x80){u16 v=readOperand16(mode,ea);sub16(d(),v);return mode==0?5:(mode==1?7:(mode==2?7+indexed_extra_:8));} break;
        case 0xc: // CMPY
            if((op&0xf0)>=0x80){u16 v=readOperand16(mode,ea);sub16(y_,v);return mode==0?5:(mode==1?7:(mode==2?7+indexed_extra_:8));} break;
        case 0xe: // LDY/LDS depending high group
            if((op&0xf0)>=0x80){u16 v=readOperand16(mode,ea); if(op<0xc0)y_=v;else{s_=v;nmi_armed_=true;} setLogic16(v);return mode==0?4:(mode==1?6:(mode==2?6+indexed_extra_:7));} break;
        case 0xf: // STY/STS
            if(mode!=0 && (op&0xf0)>=0x90){if(mode==1)ea=direct();else if(mode==2)ea=indexed();else ea=extended();u16 v=(op<0xc0)?y_:s_;store16(ea,v);return mode==1?6:(mode==2?6+indexed_extra_:7);} break;
    }
    return illegalOpcode(op,2);
}

int M6809::executePage3(u8 op) {
    if (op==0x3f) return enterSWI(0xfff2,false)+1;
    const int mode=((op>>4)&3); u16 ea=0;
    if ((op&0x0f)==0x3 && (op&0xf0)>=0x80) {u16 v=readOperand16(mode,ea);sub16(u_,v);return mode==0?5:(mode==1?7:(mode==2?7+indexed_extra_:8));}
    if ((op&0x0f)==0xc && (op&0xf0)>=0x80) {u16 v=readOperand16(mode,ea);sub16(s_,v);return mode==0?5:(mode==1?7:(mode==2?7+indexed_extra_:8));}
    return illegalOpcode(op,3);
}

} // namespace board_digdugii
