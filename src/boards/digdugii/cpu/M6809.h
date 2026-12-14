// Created by Jacob Hodgkins

#pragma once

// Created by Jacob Hodgkins
// Compact Motorola MC6809E interpreter used by the dedicated Dig Dug II core.

#include "../core/Types.h"

namespace board_digdugii {

class M6809Bus {
public:
    virtual ~M6809Bus() {}
    virtual u8 read8(u16 address) = 0;
    virtual void write8(u16 address, u8 value) = 0;
};

class M6809 {
public:
    struct State {
        u16 pc, x, y, u, s;
        u8 a, b, dp, cc;
        bool sync;
        bool cwai;
        u64 cycles;
        u64 illegalOpcodes;
    };

    explicit M6809(M6809Bus& bus);
    void reset();
    // Hardware RESET-line entry used when the board releases the sound CPU.
    // Unlike a cold emulator reset, the 6809 only guarantees DP/CC/PC reset state.
    void lineReset();
    int step();

    void setIRQ(bool asserted) { irq_ = asserted; }
    void setFIRQ(bool asserted) { firq_ = asserted; }
    void pulseNMI() { if (nmi_armed_) nmi_pending_ = true; }

    State state() const;
    u16 pc() const { return pc_; }
    u64 cycles() const { return cycles_; }
    u64 illegalOpcodeCount() const { return illegal_opcodes_; }

private:
    enum Flag : u8 { C=0x01, V=0x02, Z=0x04, N=0x08, I=0x10, H=0x20, F=0x40, E=0x80 };

    M6809Bus& bus_;
    u16 pc_, x_, y_, u_, s_;
    u8 a_, b_, dp_, cc_;
    bool irq_, firq_, nmi_pending_, nmi_armed_, sync_, cwai_;
    u64 cycles_;
    u64 illegal_opcodes_;
    int indexed_extra_;

    u8 r8(u16 a) { return bus_.read8(a); }
    void w8(u16 a, u8 v) { bus_.write8(a, v); }
    u16 r16(u16 a) { return static_cast<u16>((static_cast<u16>(r8(a)) << 8) | r8(static_cast<u16>(a + 1))); }
    void w16(u16 a, u16 v) { w8(a, static_cast<u8>(v >> 8)); w8(static_cast<u16>(a + 1), static_cast<u8>(v)); }
    u8 fetch8() { return r8(pc_++); }
    u16 fetch16() { u16 v = static_cast<u16>(fetch8()) << 8; v |= fetch8(); return v; }

    u16 d() const { return static_cast<u16>((static_cast<u16>(a_) << 8) | b_); }
    void setD(u16 v) { a_ = static_cast<u8>(v >> 8); b_ = static_cast<u8>(v); }

    void setNZ8(u8 v);
    void setNZ16(u16 v);
    void setLogic8(u8 v);
    void setLogic16(u16 v);
    u8 add8(u8 lhs, u8 rhs, u8 carry, bool half);
    u8 sub8(u8 lhs, u8 rhs, u8 borrow);
    u16 add16(u16 lhs, u16 rhs);
    u16 sub16(u16 lhs, u16 rhs);

    void pushS8(u8 v) { w8(--s_, v); }
    void pushS16(u16 v) { pushS8(static_cast<u8>(v)); pushS8(static_cast<u8>(v >> 8)); }
    u8 pullS8() { return r8(s_++); }
    u16 pullS16() { u16 hi = pullS8(); return static_cast<u16>((hi << 8) | pullS8()); }
    void pushU8(u8 v) { w8(--u_, v); }
    void pushU16(u16 v) { pushU8(static_cast<u8>(v)); pushU8(static_cast<u8>(v >> 8)); }
    u8 pullU8() { return r8(u_++); }
    u16 pullU16() { u16 hi = pullU8(); return static_cast<u16>((hi << 8) | pullU8()); }

    u16 direct();
    u16 extended();
    u16 indexed();
    u16& indexRegister(int code);

    bool condition(int code) const;
    int serviceInterrupts();
    int enterIRQ(bool firq, u16 vector);
    int enterSWI(u16 vector, bool setMasks);
    int enterNMI();
    int illegalOpcode(u8 op, int page=1);

    int executePage1(u8 op);
    int executePage2(u8 op);
    int executePage3(u8 op);
    int unaryMemory(u8 low, u16 ea);
    int unaryAccumulator(u8 low, u8& reg);

    u8 readOperand8(int mode, u16& ea);
    u16 readOperand16(int mode, u16& ea);
    int modeCycles8(int mode) const;
    int modeCycles16(int mode) const;

    void store8(u16 ea, u8 v) { w8(ea, v); setLogic8(v); }
    void store16(u16 ea, u16 v) { w16(ea, v); setLogic16(v); }
    void opDAA();
    void opEXG(bool transferOnly);
    int opPushPull(bool systemStack, bool pull);
};

} // namespace board_digdugii
