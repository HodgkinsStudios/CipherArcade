// license:BSD-3-Clause
// copyright-holders:Ernesto Corvi
// Standalone adaptation for this Pole Position project.
// Created by Jacob Hodgkins
#include "MB88xx.h"

namespace board_polepositionii {

MB88xx::MB88xx(Model model) : model_(model) { reset(); }

void MB88xx::incPc() {
    ++pc_;
    if (pc_ >= 0x40) {
        pc_ = 0;
        ++pa_;
    }
}

u8 MB88xx::readR(int port) const {
    return read_r_ ? static_cast<u8>(read_r_(port & 3) & 0x0f) : 0;
}

void MB88xx::writeR(int port, u8 value) {
    if (write_r_) write_r_(port & 3, static_cast<u8>(value & 0x0f));
}

void MB88xx::writePla(u8 index) {
    const u8 shift = (index & 0x10) ? 4 : 0;
    const u8 mask = static_cast<u8>(0x0f << shift);
    o_output_ = static_cast<u8>((o_output_ & ~mask) | ((index << shift) & mask));
    if (write_o_) write_o_(o_output_, mask);
}

void MB88xx::incrementTimer() {
    tl_ = static_cast<u8>((tl_ + 1) & 0x0f);
    if (tl_ == 0) {
        th_ = static_cast<u8>((th_ + 1) & 0x0f);
        if (th_ == 0) {
            vf_ = 1;
            pending_irq_ |= IntTimer;
        }
    }
}

void MB88xx::pioEnable(u8 value) {
    // Serial mode 0x20 clocks at parent_clock/6. MB88xx instruction cycles
    // are also parent_clock/6, so this is one serial tick per internal cycle.
    pio_ = value;
}

void MB88xx::advanceSerial(int cycles) {
    if ((pio_ & 0x30) != 0x20) return;
    while (cycles-- > 0) {
        ++sb_count_;
        if (sb_count_ >= 1000) break;
        if (!sf_) {
            const bool si = read_si_ ? read_si_() : false;
            sb_ = static_cast<u8>((sb_ >> 1) | (si ? 0x08 : 0x00));
            if (sb_count_ >= 4) {
                sf_ = 1;
                pending_irq_ |= IntSerial;
            }
        }
    }
}

int MB88xx::serviceInterrupts() {
    if (in_irq_ || !(pending_irq_ & pio_)) return 0;

    in_irq_ = true;
    u16 intpc = getPc();
    sp_[si_] = intpc;
    sp_[si_] |= static_cast<u16>((testCf() ? 1 : 0) << 15);
    sp_[si_] |= static_cast<u16>((testZf() ? 1 : 0) << 14);
    sp_[si_] |= static_cast<u16>((testSt() ? 1 : 0) << 13);
    si_ = static_cast<u8>((si_ + 1) & 3);

    if (pending_irq_ & pio_ & IntExternal) {
        pc_ = 0x02;
        ++external_interrupts_;
    } else if (pending_irq_ & pio_ & IntTimer) {
        pc_ = 0x04;
    } else if (pending_irq_ & pio_ & IntSerial) {
        pc_ = 0x06;
    }
    pa_ = 0;
    st_ = 1;
    pending_irq_ = 0;
    return 3;
}

int MB88xx::burnCycles(int cycles) {
    advanceSerial(cycles);
    if (pio_ & 0x80) {
        tp_ = static_cast<u8>(tp_ + cycles);
        while (tp_ >= TimerPrescale) {
            tp_ = static_cast<u8>(tp_ - TimerPrescale);
            incrementTimer();
        }
    }
    const int irqCycles = serviceInterrupts();
    if (irqCycles) {
        advanceSerial(irqCycles);
        if (pio_ & 0x80) {
            tp_ = static_cast<u8>(tp_ + irqCycles);
            while (tp_ >= TimerPrescale) { tp_ = static_cast<u8>(tp_ - TimerPrescale); incrementTimer(); }
        }
    }
    executed_cycles_ += static_cast<u64>(cycles + irqCycles);
    return cycles + irqCycles;
}

void MB88xx::reset() {
    data_.fill(0);
    pc_ = pa_ = si_ = a_ = x_ = y_ = 0;
    sp_.fill(0);
    st_ = 1;
    zf_ = cf_ = vf_ = sf_ = 0;
    pio_ = 0;
    th_ = tl_ = tp_ = sb_ = 0; sb_count_ = 0;
    pending_irq_ = 0;
    in_irq_ = false;
    o_output_ = 0;
    // The external pin levels are owned by the board and intentionally aren't
    // forced here; wrappers establish them when a device is wired/reset.
    executed_cycles_ = 0;
    executed_instructions_ = 0;
    external_interrupts_ = 0;
}

void MB88xx::setResetLine(bool asserted) {
    if (asserted && !reset_asserted_) reset();
    reset_asserted_ = asserted;
}

void MB88xx::setIrqLine(bool state) {
    const u8 s = state ? 1 : 0;
    if (!if_ && s && (pio_ & IntExternal)) pending_irq_ |= IntExternal;
    if_ = s;
}

void MB88xx::setTcLine(bool state) {
    const u8 s = state ? 1 : 0;
    if (ctr_ && !s && (pio_ & 0x40)) incrementTimer();
    ctr_ = s;
}

int MB88xx::step() {
    if (reset_asserted_) return 1;

    const u8 opcode = readOp(getPc());
    incPc();
    u8 arg = 0;
    int cycles = 1;
    ++executed_instructions_;

    switch (opcode) {
    case 0x00: st_ = 1; break;
    case 0x01: writePla(static_cast<u8>((testCf() ? 0x10 : 0x00) | a_)); st_ = 1; break;
    case 0x02: if (write_p_) write_p_(a_); st_ = 1; break;
    case 0x03: writeR(y_ & 3, a_); st_ = 1; break;
    case 0x04: y_ = a_; st_ = 1; break;
    case 0x05: th_ = a_; st_ = 1; break;
    case 0x06: tl_ = a_; st_ = 1; break;
    case 0x07: sb_ = a_; st_ = 1; break;
    case 0x08:
        y_ = static_cast<u8>(y_ + 1); updateStCarry(y_); y_ &= 0x0f; updateZero(y_); break;
    case 0x09:
        arg = static_cast<u8>(readMem(getEa()) + 1); updateStCarry(arg); arg &= 0x0f; updateZero(arg); writeMem(getEa(), arg); break;
    case 0x0a:
        writeMem(getEa(), a_); y_ = static_cast<u8>(y_ + 1); updateStCarry(y_); y_ &= 0x0f; updateZero(y_); break;
    case 0x0b:
        arg = readMem(getEa()); writeMem(getEa(), a_); a_ = arg; updateZero(a_); st_ = 1; break;
    case 0x0c:
        a_ = static_cast<u8>((a_ << 1) | (testCf() ? 1 : 0)); updateStCarry(a_); cf_ = st_ ^ 1; a_ &= 0x0f; updateZero(a_); break;
    case 0x0d: a_ = readMem(getEa()); updateZero(a_); st_ = 1; break;
    case 0x0e:
        arg = static_cast<u8>(readMem(getEa()) + a_ + (testCf() ? 1 : 0)); updateStCarry(arg); cf_ = st_ ^ 1; a_ = arg & 0x0f; updateZero(a_); break;
    case 0x0f: a_ &= readMem(getEa()); updateZero(a_); st_ = zf_ ^ 1; break;
    case 0x10:
        if (testCf() || a_ > 9) a_ = static_cast<u8>(a_ + 6);
        updateStCarry(a_); cf_ = st_ ^ 1; a_ &= 0x0f; break;
    case 0x11:
        if (testCf() || a_ > 9) a_ = static_cast<u8>(a_ + 10);
        updateStCarry(a_); cf_ = st_ ^ 1; a_ &= 0x0f; break;
    case 0x12: a_ = read_k_ ? static_cast<u8>(read_k_() & 0x0f) : 0; updateZero(a_); st_ = 1; break;
    case 0x13: arg = y_; a_ = readR(arg & 3); updateZero(a_); st_ = 1; break;
    case 0x14: a_ = y_; updateZero(a_); st_ = 1; break;
    case 0x15: a_ = th_; updateZero(a_); st_ = 1; break;
    case 0x16: a_ = tl_; updateZero(a_); st_ = 1; break;
    case 0x17: a_ = sb_; updateZero(a_); st_ = 1; break;
    case 0x18: y_ = static_cast<u8>(y_ - 1); updateStCarry(y_); y_ &= 0x0f; break;
    case 0x19:
        arg = static_cast<u8>(readMem(getEa()) - 1); updateStCarry(arg); arg &= 0x0f; updateZero(arg); writeMem(getEa(), arg); break;
    case 0x1a:
        writeMem(getEa(), a_); y_ = static_cast<u8>(y_ - 1); updateStCarry(y_); y_ &= 0x0f; updateZero(y_); break;
    case 0x1b: arg = x_; x_ = a_; a_ = arg; updateZero(a_); st_ = 1; break;
    case 0x1c:
        a_ = static_cast<u8>(a_ | ((testCf() ? 1 : 0) << 4)); updateStCarry(static_cast<u8>(a_ << 4)); cf_ = st_ ^ 1; a_ >>= 1; a_ &= 0x0f; updateZero(a_); break;
    case 0x1d: writeMem(getEa(), a_); st_ = 1; break;
    case 0x1e:
        arg = static_cast<u8>(readMem(getEa()) - a_ - (testCf() ? 1 : 0)); updateStCarry(arg); cf_ = st_ ^ 1; a_ = arg & 0x0f; updateZero(a_); break;
    case 0x1f: a_ |= readMem(getEa()); updateZero(a_); st_ = zf_ ^ 1; break;
    case 0x20:
        arg = readR(y_ >> 2); writeR(y_ >> 2, static_cast<u8>(arg | (1u << (y_ & 3)))); st_ = 1; break;
    case 0x21: cf_ = 1; st_ = 1; break;
    case 0x22:
        arg = readR(y_ >> 2); writeR(y_ >> 2, static_cast<u8>(arg & ~(1u << (y_ & 3)))); st_ = 1; break;
    case 0x23: cf_ = 0; st_ = 1; break;
    case 0x24: arg = readR(y_ >> 2); st_ = (arg & (1u << (y_ & 3))) ? 0 : 1; break;
    case 0x25: st_ = if_ ^ 1; break;
    case 0x26: st_ = vf_ ^ 1; vf_ = 0; break;
    case 0x27: st_ = sf_ ^ 1; if (sf_) sb_count_ = 0; sf_ = 0; break;
    case 0x28: st_ = cf_ ^ 1; break;
    case 0x29: st_ = zf_ ^ 1; break;
    case 0x2a: writeMem(getEa(), sb_); updateZero(sb_); st_ = 1; break;
    case 0x2b: sb_ = readMem(getEa()); updateZero(sb_); st_ = 1; break;
    case 0x2c:
        si_ = static_cast<u8>((si_ - 1) & 3); pc_ = static_cast<u8>(sp_[si_] & 0x3f); pa_ = static_cast<u8>((sp_[si_] >> 6) & 0x1f); st_ = 1; break;
    case 0x2d: a_ = static_cast<u8>((~a_ + 1) & 0x0f); updateStZero(a_); break;
    case 0x2e:
        arg = static_cast<u8>(readMem(getEa()) - a_); updateCarry(arg); arg &= 0x0f; updateStZero(arg); zf_ = st_ ^ 1; break;
    case 0x2f: a_ ^= readMem(getEa()); updateStZero(a_); zf_ = st_ ^ 1; break;
    case 0x30: case 0x31: case 0x32: case 0x33:
        arg = readMem(getEa()); writeMem(getEa(), static_cast<u8>(arg | (1u << (opcode & 3)))); st_ = 1; break;
    case 0x34: case 0x35: case 0x36: case 0x37:
        arg = readMem(getEa()); writeMem(getEa(), static_cast<u8>(arg & ~(1u << (opcode & 3)))); st_ = 1; break;
    case 0x38: case 0x39: case 0x3a: case 0x3b:
        arg = readMem(getEa()); st_ = (arg & (1u << (opcode & 3))) ? 0 : 1; break;
    case 0x3c:
        in_irq_ = false; si_ = static_cast<u8>((si_ - 1) & 3); pc_ = static_cast<u8>(sp_[si_] & 0x3f); pa_ = static_cast<u8>((sp_[si_] >> 6) & 0x1f); st_ = static_cast<u8>((sp_[si_] >> 13) & 1); zf_ = static_cast<u8>((sp_[si_] >> 14) & 1); cf_ = static_cast<u8>((sp_[si_] >> 15) & 1); break;
    case 0x3d:
        pa_ = static_cast<u8>(readOp(getPc()) & 0x1f); pc_ = static_cast<u8>((a_ * 4) & 0x3f); ++cycles; st_ = 1; break;
    case 0x3e:
        pioEnable(static_cast<u8>(pio_ | readOp(getPc()))); incPc(); ++cycles; st_ = 1; break;
    case 0x3f:
        pioEnable(static_cast<u8>(pio_ & ~readOp(getPc()))); incPc(); ++cycles; st_ = 1; break;
    case 0x40: case 0x41: case 0x42: case 0x43:
        arg = readR(0); arg = static_cast<u8>(arg | (1u << (opcode & 3))); writeR(0, arg); st_ = 1; break;
    case 0x44: case 0x45: case 0x46: case 0x47:
        arg = readR(0); arg = static_cast<u8>(arg & ~(1u << (opcode & 3))); writeR(0, arg); st_ = 1; break;
    case 0x48: case 0x49: case 0x4a: case 0x4b:
        arg = readR(2); st_ = (arg & (1u << (opcode & 3))) ? 0 : 1; break;
    case 0x4c: case 0x4d: case 0x4e: case 0x4f:
        st_ = (a_ & (1u << (opcode & 3))) ? 0 : 1; break;
    case 0x50: case 0x51: case 0x52: case 0x53:
        arg = readMem(opcode & 3); writeMem(opcode & 3, a_); a_ = arg; updateZero(a_); st_ = 1; break;
    case 0x54: case 0x55: case 0x56: case 0x57:
        arg = readMem(static_cast<u8>((opcode & 3) + 4)); writeMem(static_cast<u8>((opcode & 3) + 4), y_); y_ = arg; updateZero(y_); st_ = 1; break;
    case 0x58: case 0x59: case 0x5a: case 0x5b: case 0x5c: case 0x5d: case 0x5e: case 0x5f:
        x_ = opcode & 7; updateZero(x_); st_ = 1; break;
    case 0x60: case 0x61: case 0x62: case 0x63: case 0x64: case 0x65: case 0x66: case 0x67:
        arg = readOp(getPc()); incPc(); ++cycles; if (testSt()) { sp_[si_] = getPc(); si_ = static_cast<u8>((si_ + 1) & 3); pc_ = arg & 0x3f; pa_ = static_cast<u8>(((opcode & 7) << 2) | (arg >> 6)); } st_ = 1; break;
    case 0x68: case 0x69: case 0x6a: case 0x6b: case 0x6c: case 0x6d: case 0x6e: case 0x6f:
        arg = readOp(getPc()); incPc(); ++cycles; if (testSt()) { pc_ = arg & 0x3f; pa_ = static_cast<u8>(((opcode & 7) << 2) | (arg >> 6)); } st_ = 1; break;
    case 0x70: case 0x71: case 0x72: case 0x73: case 0x74: case 0x75: case 0x76: case 0x77:
    case 0x78: case 0x79: case 0x7a: case 0x7b: case 0x7c: case 0x7d: case 0x7e: case 0x7f:
        arg = static_cast<u8>((opcode & 0x0f) + a_); updateStCarry(arg); cf_ = st_ ^ 1; a_ = arg & 0x0f; updateZero(a_); break;
    case 0x80: case 0x81: case 0x82: case 0x83: case 0x84: case 0x85: case 0x86: case 0x87:
    case 0x88: case 0x89: case 0x8a: case 0x8b: case 0x8c: case 0x8d: case 0x8e: case 0x8f:
        y_ = opcode & 0x0f; updateZero(y_); st_ = 1; break;
    case 0x90: case 0x91: case 0x92: case 0x93: case 0x94: case 0x95: case 0x96: case 0x97:
    case 0x98: case 0x99: case 0x9a: case 0x9b: case 0x9c: case 0x9d: case 0x9e: case 0x9f:
        a_ = opcode & 0x0f; updateZero(a_); st_ = 1; break;
    case 0xa0: case 0xa1: case 0xa2: case 0xa3: case 0xa4: case 0xa5: case 0xa6: case 0xa7:
    case 0xa8: case 0xa9: case 0xaa: case 0xab: case 0xac: case 0xad: case 0xae: case 0xaf:
        arg = static_cast<u8>((opcode & 0x0f) - y_); updateCarry(arg); arg &= 0x0f; updateStZero(arg); zf_ = st_ ^ 1; break;
    case 0xb0: case 0xb1: case 0xb2: case 0xb3: case 0xb4: case 0xb5: case 0xb6: case 0xb7:
    case 0xb8: case 0xb9: case 0xba: case 0xbb: case 0xbc: case 0xbd: case 0xbe: case 0xbf:
        arg = static_cast<u8>((opcode & 0x0f) - a_); updateCarry(arg); arg &= 0x0f; updateStZero(arg); zf_ = st_ ^ 1; break;
    default:
        if (testSt()) pc_ = opcode & 0x3f;
        st_ = 1; break;
    }

    return burnCycles(cycles);
}

} // namespace board_polepositionii
