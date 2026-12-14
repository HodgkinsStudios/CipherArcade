#include "M6502.h"

namespace board_tetris {

M6502::M6502(M6502Bus& bus)
    : bus_(bus), pc_(0), a_(0), x_(0), y_(0), sp_(0xfd), p_(U | I),
      irq_line_(false), halted_(false), total_cycles_(0), generic_dummy_cycles_(0),
      cycle_overruns_(0), bus_cycles_this_step_(0), suppress_cycle_callback_(false),
      cycle_callback_(nullptr), cycle_user_(nullptr) {}

void M6502::accountBusCycle() {
    ++bus_cycles_this_step_;
    if (!suppress_cycle_callback_ && cycle_callback_) cycle_callback_(cycle_user_);
}

u8 M6502::rd(u16 address) {
    const u8 value = bus_.read(address);
    accountBusCycle();
    return value;
}

void M6502::wr(u16 address, u8 value) {
    bus_.write(address, value);
    accountBusCycle();
}

u16 M6502::fetch16() {
    const u8 lo = fetch8();
    const u8 hi = fetch8();
    return static_cast<u16>(lo | (static_cast<u16>(hi) << 8));
}

u16 M6502::read16(u16 address) {
    const u8 lo = rd(address);
    const u8 hi = rd(static_cast<u16>(address + 1));
    return static_cast<u16>(lo | (static_cast<u16>(hi) << 8));
}

u16 M6502::read16Bug(u16 address) {
    const u8 lo = rd(address);
    const u16 hiAddress = static_cast<u16>((address & 0xff00) | ((address + 1) & 0x00ff));
    const u8 hi = rd(hiAddress);
    return static_cast<u16>(lo | (static_cast<u16>(hi) << 8));
}

void M6502::reset() {
    a_ = x_ = y_ = 0;
    // NMOS reset is a seven-cycle bus sequence. Starting the deterministic
    // power-on stack latch at $00 and performing the three reset stack reads
    // leaves S=$FD, matching the hardware-visible post-reset state.
    sp_ = 0x00;
    p_ = U | I;
    irq_line_ = false;
    halted_ = false;
    total_cycles_ = 0;
    generic_dummy_cycles_ = 0;
    cycle_overruns_ = 0;
    bus_cycles_this_step_ = 0;
    suppress_cycle_callback_ = false;

    dummyRead(0x0000);
    dummyRead(0x0000);
    dummyRead(static_cast<u16>(0x0100 | sp_)); --sp_;
    dummyRead(static_cast<u16>(0x0100 | sp_)); --sp_;
    dummyRead(static_cast<u16>(0x0100 | sp_)); --sp_;
    pc_ = read16(0xfffc);
    total_cycles_ = 7;
    bus_cycles_this_step_ = 0;
}

u16 M6502::zp() { return fetch8(); }

u16 M6502::zpx() {
    const u8 base = fetch8();
    dummyRead(base);
    return static_cast<u8>(base + x_);
}

u16 M6502::zpy() {
    const u8 base = fetch8();
    dummyRead(base);
    return static_cast<u8>(base + y_);
}

u16 M6502::abs() { return fetch16(); }

static u16 indexedDummyAddress(u16 base, u16 out) {
    return static_cast<u16>((base & 0xff00u) | (out & 0x00ffu));
}

u16 M6502::abxRead(bool& cross) {
    const u16 base = fetch16();
    const u16 out = static_cast<u16>(base + x_);
    cross = (base & 0xff00) != (out & 0xff00);
    if (cross) dummyRead(indexedDummyAddress(base, out));
    return out;
}

u16 M6502::abyRead(bool& cross) {
    const u16 base = fetch16();
    const u16 out = static_cast<u16>(base + y_);
    cross = (base & 0xff00) != (out & 0xff00);
    if (cross) dummyRead(indexedDummyAddress(base, out));
    return out;
}

u16 M6502::abxWrite() {
    const u16 base = fetch16();
    const u16 out = static_cast<u16>(base + x_);
    dummyRead(indexedDummyAddress(base, out));
    return out;
}

u16 M6502::abyWrite() {
    const u16 base = fetch16();
    const u16 out = static_cast<u16>(base + y_);
    dummyRead(indexedDummyAddress(base, out));
    return out;
}

u16 M6502::izx() {
    const u8 operand = fetch8();
    dummyRead(operand);
    const u8 base = static_cast<u8>(operand + x_);
    const u8 lo = rd(base);
    const u8 hi = rd(static_cast<u8>(base + 1));
    return static_cast<u16>(lo | (static_cast<u16>(hi) << 8));
}

u16 M6502::izyRead(bool& cross) {
    const u8 base = fetch8();
    const u8 lo = rd(base);
    const u8 hi = rd(static_cast<u8>(base + 1));
    const u16 raw = static_cast<u16>(lo | (static_cast<u16>(hi) << 8));
    const u16 out = static_cast<u16>(raw + y_);
    cross = (raw & 0xff00) != (out & 0xff00);
    if (cross) dummyRead(indexedDummyAddress(raw, out));
    return out;
}

u16 M6502::izyWrite() {
    const u8 base = fetch8();
    const u8 lo = rd(base);
    const u8 hi = rd(static_cast<u8>(base + 1));
    const u16 raw = static_cast<u16>(lo | (static_cast<u16>(hi) << 8));
    const u16 out = static_cast<u16>(raw + y_);
    dummyRead(indexedDummyAddress(raw, out));
    return out;
}

int M6502::branch(bool condition) {
    const s8 rel = static_cast<s8>(fetch8());
    if (!condition) return 2;
    const u16 old = pc_;
    const u16 target = static_cast<u16>(pc_ + rel);
    dummyRead(old);
    if ((old & 0xff00) != (target & 0xff00))
        dummyRead(static_cast<u16>((old & 0xff00) | (target & 0x00ff)));
    pc_ = target;
    return 3 + (((old ^ pc_) & 0xff00) ? 1 : 0);
}

void M6502::opCMP(u8 reg, u8 value) {
    const u16 t = static_cast<u16>(reg) - value;
    setFlag(C, reg >= value);
    setNZ(static_cast<u8>(t));
}

u8 M6502::opASL(u8 v) { setFlag(C, v & 0x80); v = static_cast<u8>(v << 1); setNZ(v); return v; }
u8 M6502::opLSR(u8 v) { setFlag(C, v & 1); v = static_cast<u8>(v >> 1); setNZ(v); return v; }
u8 M6502::opROL(u8 v) { const bool c = flag(C); setFlag(C, v & 0x80); v = static_cast<u8>((v << 1) | (c ? 1 : 0)); setNZ(v); return v; }
u8 M6502::opROR(u8 v) { const bool c = flag(C); setFlag(C, v & 1); v = static_cast<u8>((v >> 1) | (c ? 0x80 : 0)); setNZ(v); return v; }

void M6502::opADC(u8 value) {
    const u8 oldA = a_;
    const unsigned binary = static_cast<unsigned>(oldA) + value + (flag(C) ? 1u : 0u);
    const u8 binaryResult = static_cast<u8>(binary);
    setFlag(V, ((~(oldA ^ value) & (oldA ^ binaryResult)) & 0x80) != 0);

    if (flag(D)) {
        unsigned lo = (oldA & 0x0f) + (value & 0x0f) + (flag(C) ? 1u : 0u);
        unsigned hi = (oldA >> 4) + (value >> 4);
        if (lo > 9) { lo += 6; ++hi; }
        if (hi > 9) hi += 6;
        setFlag(C, hi > 0x0f);
        a_ = static_cast<u8>((hi << 4) | (lo & 0x0f));
        // NMOS 6502 N/Z/V reflect the binary ALU result in decimal mode.
        setFlag(Z, binaryResult == 0);
        setFlag(N, binaryResult & 0x80);
    } else {
        setFlag(C, binary > 0xff);
        a_ = binaryResult;
        setNZ(a_);
    }
}

void M6502::opSBC(u8 value) {
    const u8 oldA = a_;
    const int borrow = flag(C) ? 0 : 1;
    const int binarySigned = static_cast<int>(oldA) - static_cast<int>(value) - borrow;
    const u8 binaryResult = static_cast<u8>(binarySigned);
    setFlag(C, binarySigned >= 0);
    setFlag(V, (((oldA ^ value) & (oldA ^ binaryResult)) & 0x80) != 0);

    if (flag(D)) {
        int lo = static_cast<int>(oldA & 0x0f) - static_cast<int>(value & 0x0f) - borrow;
        int hi = static_cast<int>(oldA >> 4) - static_cast<int>(value >> 4);
        if (lo < 0) { lo -= 6; --hi; }
        if (hi < 0) hi -= 6;
        a_ = static_cast<u8>(((hi << 4) & 0xf0) | (lo & 0x0f));
        setFlag(Z, binaryResult == 0);
        setFlag(N, binaryResult & 0x80);
    } else {
        a_ = binaryResult;
        setNZ(a_);
    }
}

int M6502::serviceIRQ() {
    // NMOS 6502 IRQ entry performs two discarded opcode reads before the
    // three stack writes and two vector reads. These reads are observable by
    // Atari's Slapstic state machine.
    dummyRead(pc_);
    dummyRead(pc_);
    push16(pc_);
    push(static_cast<u8>((p_ & ~B) | U));
    setFlag(I, true);
    pc_ = read16(0xfffe);
    return 7;
}

int M6502::illegalNOP(u8 op) {
    bool cross = false;
    switch (op) {
        case 0x1a: case 0x3a: case 0x5a: case 0x7a: case 0xda: case 0xfa:
            dummyRead(pc_); return 2;
        case 0x80: case 0x82: case 0x89: case 0xc2: case 0xe2:
            fetch8(); return 2;
        case 0x04: case 0x44: case 0x64:
            { const u16 a = zp(); dummyRead(a); return 3; }
        case 0x14: case 0x34: case 0x54: case 0x74: case 0xd4: case 0xf4:
            { const u16 a = zpx(); dummyRead(a); return 4; }
        case 0x0c:
            { const u16 a = abs(); dummyRead(a); return 4; }
        case 0x1c: case 0x3c: case 0x5c: case 0x7c: case 0xdc: case 0xfc:
            { const u16 a = abxRead(cross); dummyRead(a); return 4 + (cross ? 1 : 0); }
        default:
            // KIL/other undocumented opcodes are not used by the original game.
            // Stop rather than silently marching through corrupted execution.
            halted_ = true;
            dummyRead(pc_);
            return 2;
    }
}

int M6502::step() {
    bus_cycles_this_step_ = 0;
    if (halted_) { dummyRead(pc_); ++total_cycles_; return 1; }
    if (irq_line_ && !flag(I)) {
        const int c = serviceIRQ(); total_cycles_ += c; return c;
    }

    const u8 op = fetch8();
    bool cross = false;
    u16 ad = 0;
    u8 v = 0;
    int cycles = 0;

#define READ_OP(expr, address_expr, base) do { ad=(address_expr); (expr); cycles=(base); } while(0)
#define READ_OP_X(expr, address_expr, base) do { ad=(address_expr); (expr); cycles=(base)+(cross?1:0); } while(0)
#define RMW(opfun, address_expr, base) do { ad=(address_expr); v=rd(ad); wr(ad,v); v=(opfun)(v); wr(ad,v); cycles=(base); } while(0)

    switch (op) {
        // ORA
        case 0x01: READ_OP(a_ |= rd(ad), izx(), 6); setNZ(a_); break;
        case 0x05: READ_OP(a_ |= rd(ad), zp(), 3); setNZ(a_); break;
        case 0x09: a_ |= fetch8(); setNZ(a_); cycles=2; break;
        case 0x0d: READ_OP(a_ |= rd(ad), abs(), 4); setNZ(a_); break;
        case 0x11: READ_OP_X(a_ |= rd(ad), izyRead(cross), 5); setNZ(a_); break;
        case 0x15: READ_OP(a_ |= rd(ad), zpx(), 4); setNZ(a_); break;
        case 0x19: READ_OP_X(a_ |= rd(ad), abyRead(cross), 4); setNZ(a_); break;
        case 0x1d: READ_OP_X(a_ |= rd(ad), abxRead(cross), 4); setNZ(a_); break;

        // AND
        case 0x21: READ_OP(a_ &= rd(ad), izx(), 6); setNZ(a_); break;
        case 0x25: READ_OP(a_ &= rd(ad), zp(), 3); setNZ(a_); break;
        case 0x29: a_ &= fetch8(); setNZ(a_); cycles=2; break;
        case 0x2d: READ_OP(a_ &= rd(ad), abs(), 4); setNZ(a_); break;
        case 0x31: READ_OP_X(a_ &= rd(ad), izyRead(cross), 5); setNZ(a_); break;
        case 0x35: READ_OP(a_ &= rd(ad), zpx(), 4); setNZ(a_); break;
        case 0x39: READ_OP_X(a_ &= rd(ad), abyRead(cross), 4); setNZ(a_); break;
        case 0x3d: READ_OP_X(a_ &= rd(ad), abxRead(cross), 4); setNZ(a_); break;

        // EOR
        case 0x41: READ_OP(a_ ^= rd(ad), izx(), 6); setNZ(a_); break;
        case 0x45: READ_OP(a_ ^= rd(ad), zp(), 3); setNZ(a_); break;
        case 0x49: a_ ^= fetch8(); setNZ(a_); cycles=2; break;
        case 0x4d: READ_OP(a_ ^= rd(ad), abs(), 4); setNZ(a_); break;
        case 0x51: READ_OP_X(a_ ^= rd(ad), izyRead(cross), 5); setNZ(a_); break;
        case 0x55: READ_OP(a_ ^= rd(ad), zpx(), 4); setNZ(a_); break;
        case 0x59: READ_OP_X(a_ ^= rd(ad), abyRead(cross), 4); setNZ(a_); break;
        case 0x5d: READ_OP_X(a_ ^= rd(ad), abxRead(cross), 4); setNZ(a_); break;

        // ADC
        case 0x61: READ_OP(opADC(rd(ad)), izx(), 6); break;
        case 0x65: READ_OP(opADC(rd(ad)), zp(), 3); break;
        case 0x69: opADC(fetch8()); cycles=2; break;
        case 0x6d: READ_OP(opADC(rd(ad)), abs(), 4); break;
        case 0x71: READ_OP_X(opADC(rd(ad)), izyRead(cross), 5); break;
        case 0x75: READ_OP(opADC(rd(ad)), zpx(), 4); break;
        case 0x79: READ_OP_X(opADC(rd(ad)), abyRead(cross), 4); break;
        case 0x7d: READ_OP_X(opADC(rd(ad)), abxRead(cross), 4); break;

        // SBC
        case 0xe1: READ_OP(opSBC(rd(ad)), izx(), 6); break;
        case 0xe5: READ_OP(opSBC(rd(ad)), zp(), 3); break;
        case 0xe9: case 0xeb: opSBC(fetch8()); cycles=2; break;
        case 0xed: READ_OP(opSBC(rd(ad)), abs(), 4); break;
        case 0xf1: READ_OP_X(opSBC(rd(ad)), izyRead(cross), 5); break;
        case 0xf5: READ_OP(opSBC(rd(ad)), zpx(), 4); break;
        case 0xf9: READ_OP_X(opSBC(rd(ad)), abyRead(cross), 4); break;
        case 0xfd: READ_OP_X(opSBC(rd(ad)), abxRead(cross), 4); break;

        // LDA
        case 0xa1: READ_OP(a_=rd(ad), izx(), 6); setNZ(a_); break;
        case 0xa5: READ_OP(a_=rd(ad), zp(), 3); setNZ(a_); break;
        case 0xa9: a_=fetch8(); setNZ(a_); cycles=2; break;
        case 0xad: READ_OP(a_=rd(ad), abs(), 4); setNZ(a_); break;
        case 0xb1: READ_OP_X(a_=rd(ad), izyRead(cross), 5); setNZ(a_); break;
        case 0xb5: READ_OP(a_=rd(ad), zpx(), 4); setNZ(a_); break;
        case 0xb9: READ_OP_X(a_=rd(ad), abyRead(cross), 4); setNZ(a_); break;
        case 0xbd: READ_OP_X(a_=rd(ad), abxRead(cross), 4); setNZ(a_); break;

        // LDX
        case 0xa2: x_=fetch8(); setNZ(x_); cycles=2; break;
        case 0xa6: READ_OP(x_=rd(ad), zp(), 3); setNZ(x_); break;
        case 0xae: READ_OP(x_=rd(ad), abs(), 4); setNZ(x_); break;
        case 0xb6: READ_OP(x_=rd(ad), zpy(), 4); setNZ(x_); break;
        case 0xbe: READ_OP_X(x_=rd(ad), abyRead(cross), 4); setNZ(x_); break;

        // LDY
        case 0xa0: y_=fetch8(); setNZ(y_); cycles=2; break;
        case 0xa4: READ_OP(y_=rd(ad), zp(), 3); setNZ(y_); break;
        case 0xac: READ_OP(y_=rd(ad), abs(), 4); setNZ(y_); break;
        case 0xb4: READ_OP(y_=rd(ad), zpx(), 4); setNZ(y_); break;
        case 0xbc: READ_OP_X(y_=rd(ad), abxRead(cross), 4); setNZ(y_); break;

        // STA/STX/STY
        case 0x81: ad=izx(); wr(ad,a_); cycles=6; break;
        case 0x85: ad=zp(); wr(ad,a_); cycles=3; break;
        case 0x8d: ad=abs(); wr(ad,a_); cycles=4; break;
        case 0x91: ad=izyWrite(); wr(ad,a_); cycles=6; break;
        case 0x95: ad=zpx(); wr(ad,a_); cycles=4; break;
        case 0x99: ad=abyWrite(); wr(ad,a_); cycles=5; break;
        case 0x9d: ad=abxWrite(); wr(ad,a_); cycles=5; break;
        case 0x86: ad=zp(); wr(ad,x_); cycles=3; break;
        case 0x96: ad=zpy(); wr(ad,x_); cycles=4; break;
        case 0x8e: ad=abs(); wr(ad,x_); cycles=4; break;
        case 0x84: ad=zp(); wr(ad,y_); cycles=3; break;
        case 0x94: ad=zpx(); wr(ad,y_); cycles=4; break;
        case 0x8c: ad=abs(); wr(ad,y_); cycles=4; break;

        // CMP/CPX/CPY
        case 0xc1: READ_OP(opCMP(a_,rd(ad)), izx(), 6); break;
        case 0xc5: READ_OP(opCMP(a_,rd(ad)), zp(), 3); break;
        case 0xc9: opCMP(a_,fetch8()); cycles=2; break;
        case 0xcd: READ_OP(opCMP(a_,rd(ad)), abs(), 4); break;
        case 0xd1: READ_OP_X(opCMP(a_,rd(ad)), izyRead(cross), 5); break;
        case 0xd5: READ_OP(opCMP(a_,rd(ad)), zpx(), 4); break;
        case 0xd9: READ_OP_X(opCMP(a_,rd(ad)), abyRead(cross), 4); break;
        case 0xdd: READ_OP_X(opCMP(a_,rd(ad)), abxRead(cross), 4); break;
        case 0xe0: opCMP(x_,fetch8()); cycles=2; break;
        case 0xe4: READ_OP(opCMP(x_,rd(ad)), zp(), 3); break;
        case 0xec: READ_OP(opCMP(x_,rd(ad)), abs(), 4); break;
        case 0xc0: opCMP(y_,fetch8()); cycles=2; break;
        case 0xc4: READ_OP(opCMP(y_,rd(ad)), zp(), 3); break;
        case 0xcc: READ_OP(opCMP(y_,rd(ad)), abs(), 4); break;

        // BIT
        case 0x24: ad=zp(); v=rd(ad); setFlag(Z,(a_&v)==0); setFlag(N,v&0x80); setFlag(V,v&0x40); cycles=3; break;
        case 0x2c: ad=abs(); v=rd(ad); setFlag(Z,(a_&v)==0); setFlag(N,v&0x80); setFlag(V,v&0x40); cycles=4; break;

        // ASL/LSR/ROL/ROR
        case 0x06: RMW(opASL,zp(),5); break; case 0x16: RMW(opASL,zpx(),6); break;
        case 0x0e: RMW(opASL,abs(),6); break; case 0x1e: RMW(opASL,abxWrite(),7); break;
        case 0x0a: dummyRead(pc_); a_=opASL(a_); cycles=2; break;
        case 0x46: RMW(opLSR,zp(),5); break; case 0x56: RMW(opLSR,zpx(),6); break;
        case 0x4e: RMW(opLSR,abs(),6); break; case 0x5e: RMW(opLSR,abxWrite(),7); break;
        case 0x4a: dummyRead(pc_); a_=opLSR(a_); cycles=2; break;
        case 0x26: RMW(opROL,zp(),5); break; case 0x36: RMW(opROL,zpx(),6); break;
        case 0x2e: RMW(opROL,abs(),6); break; case 0x3e: RMW(opROL,abxWrite(),7); break;
        case 0x2a: dummyRead(pc_); a_=opROL(a_); cycles=2; break;
        case 0x66: RMW(opROR,zp(),5); break; case 0x76: RMW(opROR,zpx(),6); break;
        case 0x6e: RMW(opROR,abs(),6); break; case 0x7e: RMW(opROR,abxWrite(),7); break;
        case 0x6a: dummyRead(pc_); a_=opROR(a_); cycles=2; break;

        // INC/DEC memory
        case 0xe6: ad=zp();  v=rd(ad); wr(ad,v); v=static_cast<u8>(v+1); wr(ad,v); setNZ(v); cycles=5; break;
        case 0xf6: ad=zpx(); v=rd(ad); wr(ad,v); v=static_cast<u8>(v+1); wr(ad,v); setNZ(v); cycles=6; break;
        case 0xee: ad=abs(); v=rd(ad); wr(ad,v); v=static_cast<u8>(v+1); wr(ad,v); setNZ(v); cycles=6; break;
        case 0xfe: ad=abxWrite(); v=rd(ad); wr(ad,v); v=static_cast<u8>(v+1); wr(ad,v); setNZ(v); cycles=7; break;
        case 0xc6: ad=zp();  v=rd(ad); wr(ad,v); v=static_cast<u8>(v-1); wr(ad,v); setNZ(v); cycles=5; break;
        case 0xd6: ad=zpx(); v=rd(ad); wr(ad,v); v=static_cast<u8>(v-1); wr(ad,v); setNZ(v); cycles=6; break;
        case 0xce: ad=abs(); v=rd(ad); wr(ad,v); v=static_cast<u8>(v-1); wr(ad,v); setNZ(v); cycles=6; break;
        case 0xde: ad=abxWrite(); v=rd(ad); wr(ad,v); v=static_cast<u8>(v-1); wr(ad,v); setNZ(v); cycles=7; break;

        // Branches
        case 0x10: cycles=branch(!flag(N)); break; case 0x30: cycles=branch(flag(N)); break;
        case 0x50: cycles=branch(!flag(V)); break; case 0x70: cycles=branch(flag(V)); break;
        case 0x90: cycles=branch(!flag(C)); break; case 0xb0: cycles=branch(flag(C)); break;
        case 0xd0: cycles=branch(!flag(Z)); break; case 0xf0: cycles=branch(flag(Z)); break;

        // Jumps/subroutines/interrupts
        case 0x4c: pc_=fetch16(); cycles=3; break;
        case 0x6c: pc_=read16Bug(fetch16()); cycles=5; break;
        case 0x20: {
            const u8 lo=fetch8();
            dummyRead(static_cast<u16>(0x0100 | sp_));
            push(static_cast<u8>(pc_ >> 8));
            push(static_cast<u8>(pc_));
            const u8 hi=fetch8();
            pc_=static_cast<u16>(lo | (static_cast<u16>(hi)<<8));
            cycles=6; break;
        }
        case 0x60: {
            dummyRead(pc_);
            dummyRead(static_cast<u16>(0x0100 | sp_));
            const u16 ret=pop16();
            dummyRead(ret);
            pc_=static_cast<u16>(ret+1); cycles=6; break;
        }
        case 0x00: fetch8(); push16(pc_); push(static_cast<u8>(p_|B|U)); setFlag(I,true); pc_=read16(0xfffe); cycles=7; break;
        case 0x40: {
            dummyRead(pc_);
            dummyRead(static_cast<u16>(0x0100 | sp_));
            p_=static_cast<u8>((pop() & ~B) | U);
            pc_=pop16(); cycles=6; break;
        }

        // Stack
        case 0x48: dummyRead(pc_); push(a_); cycles=3; break;
        case 0x68: dummyRead(pc_); dummyRead(static_cast<u16>(0x0100 | sp_)); a_=pop(); setNZ(a_); cycles=4; break;
        case 0x08: dummyRead(pc_); push(static_cast<u8>(p_|B|U)); cycles=3; break;
        case 0x28: dummyRead(pc_); dummyRead(static_cast<u16>(0x0100 | sp_)); p_=static_cast<u8>((pop() & ~B) | U); cycles=4; break;

        // Register transfers/increments
        case 0xaa: dummyRead(pc_); x_=a_; setNZ(x_); cycles=2; break; case 0x8a: dummyRead(pc_); a_=x_; setNZ(a_); cycles=2; break;
        case 0xa8: dummyRead(pc_); y_=a_; setNZ(y_); cycles=2; break; case 0x98: dummyRead(pc_); a_=y_; setNZ(a_); cycles=2; break;
        case 0xba: dummyRead(pc_); x_=sp_; setNZ(x_); cycles=2; break; case 0x9a: dummyRead(pc_); sp_=x_; cycles=2; break;
        case 0xe8: dummyRead(pc_); ++x_; setNZ(x_); cycles=2; break; case 0xca: dummyRead(pc_); --x_; setNZ(x_); cycles=2; break;
        case 0xc8: dummyRead(pc_); ++y_; setNZ(y_); cycles=2; break; case 0x88: dummyRead(pc_); --y_; setNZ(y_); cycles=2; break;

        // Flags / NOP
        case 0x18: dummyRead(pc_); setFlag(C,false); cycles=2; break; case 0x38: dummyRead(pc_); setFlag(C,true); cycles=2; break;
        case 0x58: dummyRead(pc_); setFlag(I,false); cycles=2; break; case 0x78: dummyRead(pc_); setFlag(I,true); cycles=2; break;
        case 0xb8: dummyRead(pc_); setFlag(V,false); cycles=2; break; case 0xd8: dummyRead(pc_); setFlag(D,false); cycles=2; break;
        case 0xf8: dummyRead(pc_); setFlag(D,true); cycles=2; break; case 0xea: dummyRead(pc_); cycles=2; break;

        default: cycles=illegalNOP(op); break;
    }

#undef RMW
#undef READ_OP_X
#undef READ_OP

    p_ |= U;

    // Every NMOS cycle has a bus transaction. Exact handlers above provide
    // the documented dummy reads/writes as well as functional accesses. If a
    // rarely-used path is shorter, keep board time and Slapstic observation
    // coherent with benign discarded reads at the current PC.
    while (bus_cycles_this_step_ < cycles) {
        ++generic_dummy_cycles_;
        dummyRead(pc_);
    }
    if (bus_cycles_this_step_ > cycles) {
        cycle_overruns_ += static_cast<u64>(bus_cycles_this_step_ - cycles);
        cycles = bus_cycles_this_step_;
    }

    total_cycles_ += static_cast<u64>(cycles);
    return cycles;
}

} // namespace board_tetris
