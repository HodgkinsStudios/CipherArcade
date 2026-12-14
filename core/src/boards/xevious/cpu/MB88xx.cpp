// Created by Jacob Hodgkins
// Standalone MB88xx core for Xevious custom MCU execution.
// Adapted from MAME's BSD-3-Clause MB88xx core; see THIRD_PARTY_NOTICES.md.
#include "MB88xx.h"
#include <algorithm>

namespace board_xevious {

MB88xx::MB88xx(Model model) : model_(model) {
    if (model_ == Model::MB8842) {
        program_size_ = 0x800;
        data_size_ = 0x80;
    } else {
        program_size_ = 0x400;
        data_size_ = 0x40;
    }
    reset();
}

bool MB88xx::loadProgram(const u8* bytes, std::size_t size) {
    if (!bytes || size != program_size_) return false;
    std::fill(program_.begin(), program_.end(), 0xff);
    std::copy(bytes, bytes + size, program_.begin());
    return true;
}

void MB88xx::setReadR(int port, Read8 cb) {
    if (port >= 0 && port < 4) read_r_[std::size_t(port)] = cb;
}
void MB88xx::setWriteR(int port, Write8 cb) {
    if (port >= 0 && port < 4) write_r_[std::size_t(port)] = cb;
}

void MB88xx::reset() {
    pc_=pa_=si_=a_=x_=y_=0;
    sp_.fill(0);
    st_=1; zf_=cf_=vf_=sf_=0;
    pio_=th_=tl_=tp_=sb_=0;
    sb_count_=0; serial_enabled_=false; pending_irq_=0; in_irq_=false; cycles_=0;
    // CPU RESET does not clear MB88xx internal RAM or external-line/output latches.
}

u8 MB88xx::readProgram(u16 address) const {
    return program_[std::size_t(address) & (program_size_-1)];
}
u8 MB88xx::readData(u8 address) const {
    return data_[std::size_t(address) & (data_size_-1)] & 0x0f;
}
void MB88xx::writeData(u8 address, u8 value) {
    data_[std::size_t(address) & (data_size_-1)] = value & 0x0f;
}
u8 MB88xx::readR(int port) const {
    const Read8& cb = read_r_[std::size_t(port & 3)];
    return cb ? (cb() & 0x0f) : 0;
}
void MB88xx::writeR(int port, u8 value) {
    Write8& cb = write_r_[std::size_t(port & 3)];
    if (cb) cb(value & 0x0f);
}
void MB88xx::incrementPC() {
    ++pc_;
    if (pc_ >= 0x40) {
        pc_=0;
        pa_ = u8(pa_ + 1);
    }
}
void MB88xx::updateStCarry(int value) { st_ = (value & 0x10) ? 0 : 1; }
void MB88xx::updateStZero(int value) { st_ = (value == 0) ? 0 : 1; }
void MB88xx::updateCarry(int value) { cf_ = ((value & 0x10) == 0) ? 0 : 1; }
void MB88xx::updateZero(int value) { zf_ = (value != 0) ? 0 : 1; }

void MB88xx::writePLA(u8 index) {
    const u8 shift = (index & 0x10) ? 4 : 0;
    const u8 mask = u8(0x0f << shift);
    o_output_ = u8((o_output_ & ~mask) | ((index << shift) & mask));
    if (write_o_) write_o_(o_output_, mask);
}

void MB88xx::enablePIO(u8 value) {
    // MB88xx serial mode 0x20 is used by the 51XX firmware as an internal
    // timing source.  Its serial clock is the device clock / 6, exactly one
    // MB88xx machine-cycle at the clocks used on Xevious.
    const u8 serialMode = value & 0x30;
    serial_enabled_ = (serialMode == 0x20);
    if (serialMode == 0) serial_enabled_ = false;
    // 0x10/0x30 are unsupported in MAME as well; the Namco firmwares used
    // here never request them, so keeping them disabled is deterministic.
    pio_ = value;
}

void MB88xx::serialTick() {
    if (!serial_enabled_) return;
    ++sb_count_;
    if (!sf_) {
        // SI is unconnected on Namco 50/51/54 in Xevious, so it resolves low.
        sb_ = u8(sb_ >> 1);
        if (sb_count_ >= 4) {
            sf_ = 1;
            pending_irq_ |= IRQ_SERIAL;
        }
    }
    if (sb_count_ >= 1000) serial_enabled_ = false;
}

void MB88xx::incrementTimer() {
    tl_ = u8((tl_ + 1) & 0x0f);
    if (!tl_) {
        th_ = u8((th_ + 1) & 0x0f);
        if (!th_) {
            vf_=1;
            pending_irq_ |= IRQ_TIMER;
        }
    }
}

void MB88xx::setIrq(bool asserted) {
    const u8 level = asserted ? 1 : 0;
    if (!if_ && level && (pio_ & IRQ_EXTERNAL)) pending_irq_ |= IRQ_EXTERNAL;
    if_ = level;
}
void MB88xx::setTC(bool level) {
    const u8 now = level ? 1 : 0;
    if (ctr_ && !now && (pio_ & 0x40)) incrementTimer();
    ctr_ = now;
}

int MB88xx::burnCycles(int count) {
    cycles_ += u64(count);
    if (pio_ & 0x80) {
        tp_ = u8(tp_ + count);
        while (tp_ >= TIMER_PRESCALE) {
            tp_ = u8(tp_ - TIMER_PRESCALE);
            incrementTimer();
        }
    }
    for (int i=0; i<count; ++i) serialTick();

    int extra=0;
    if (!in_irq_ && (pending_irq_ & pio_)) {
        in_irq_=true;
        u16 intpc = pc();
        sp_[si_] = u16(intpc | (u16(cf_ & 1) << 15) | (u16(zf_ & 1) << 14) | (u16(st_ & 1) << 13));
        si_ = u8((si_ + 1) & 3);

        if (pending_irq_ & pio_ & IRQ_EXTERNAL) pc_=0x02;
        else if (pending_irq_ & pio_ & IRQ_TIMER) pc_=0x04;
        else if (pending_irq_ & pio_ & IRQ_SERIAL) pc_=0x06;
        pa_=0;
        st_=1;
        pending_irq_=0;
        extra=3;
        cycles_ += 3;
        if (pio_ & 0x80) {
            tp_ = u8(tp_ + 3);
            while (tp_ >= TIMER_PRESCALE) {
                tp_ = u8(tp_ - TIMER_PRESCALE);
                incrementTimer();
            }
        }
        for (int i=0; i<3; ++i) serialTick();
    }
    return count + extra;
}

int MB88xx::step() {
    const u8 opcode = readProgram(pc());
    incrementPC();
    int oc=1;
    u8 arg=0;

    switch (opcode) {
        case 0x00: st_=1; break;
        case 0x01: writePLA(u8((cf_ << 4) | a_)); st_=1; break;
        case 0x02: if (write_p_) write_p_(a_ & 0x0f); st_=1; break;
        case 0x03: writeR(y_ & 3, a_); st_=1; break;
        case 0x04: y_=a_; st_=1; break;
        case 0x05: th_=a_; st_=1; break;
        case 0x06: tl_=a_; st_=1; break;
        case 0x07: sb_=a_; st_=1; break;
        case 0x08:
            y_=u8(y_+1); updateStCarry(y_); y_&=0x0f; updateZero(y_); break;
        case 0x09:
            arg=readData(u8(effectiveAddress())); arg=u8(arg+1); updateStCarry(arg); arg&=0x0f; updateZero(arg); writeData(u8(effectiveAddress()),arg); break;
        case 0x0a:
            writeData(u8(effectiveAddress()),a_); y_=u8(y_+1); updateStCarry(y_); y_&=0x0f; updateZero(y_); break;
        case 0x0b:
            arg=readData(u8(effectiveAddress())); writeData(u8(effectiveAddress()),a_); a_=arg; updateZero(a_); st_=1; break;
        case 0x0c: {
            int v=(int(a_)<<1) | (cf_&1); updateStCarry(v); cf_=st_^1; a_=u8(v&0x0f); updateZero(a_); break;
        }
        case 0x0d: a_=readData(u8(effectiveAddress())); updateZero(a_); st_=1; break;
        case 0x0e: {
            int v=int(readData(u8(effectiveAddress())))+int(a_)+int(cf_&1); updateStCarry(v); cf_=st_^1; a_=u8(v&0x0f); updateZero(a_); break;
        }
        case 0x0f: a_ &= readData(u8(effectiveAddress())); updateZero(a_); st_=zf_^1; break;
        case 0x10: {
            int v=a_; if (cf_ || a_>9) v+=6; updateStCarry(v); cf_=st_^1; a_=u8(v&0x0f); break;
        }
        case 0x11: {
            int v=a_; if (cf_ || a_>9) v+=10; updateStCarry(v); cf_=st_^1; a_=u8(v&0x0f); break;
        }
        case 0x12: a_=(read_k_?read_k_():0)&0x0f; updateZero(a_); st_=1; break;
        case 0x13: a_=readR(y_&3); updateZero(a_); st_=1; break;
        case 0x14: a_=y_; updateZero(a_); st_=1; break;
        case 0x15: a_=th_; updateZero(a_); st_=1; break;
        case 0x16: a_=tl_; updateZero(a_); st_=1; break;
        case 0x17: a_=sb_; updateZero(a_); st_=1; break;
        case 0x18:
            y_=u8(y_-1); updateStCarry(y_); y_&=0x0f; break;
        case 0x19:
            arg=readData(u8(effectiveAddress())); arg=u8(arg-1); updateStCarry(arg); arg&=0x0f; updateZero(arg); writeData(u8(effectiveAddress()),arg); break;
        case 0x1a:
            writeData(u8(effectiveAddress()),a_); y_=u8(y_-1); updateStCarry(y_); y_&=0x0f; updateZero(y_); break;
        case 0x1b: arg=x_; x_=a_; a_=arg; updateZero(a_); st_=1; break;
        case 0x1c: {
            int v=int(a_) | (int(cf_&1)<<4); updateStCarry(v<<4); cf_=st_^1; a_=u8((v>>1)&0x0f); updateZero(a_); break;
        }
        case 0x1d: writeData(u8(effectiveAddress()),a_); st_=1; break;
        case 0x1e: {
            arg=readData(u8(effectiveAddress())); arg=u8(arg-a_); arg=u8(arg-(cf_&1)); updateStCarry(arg); cf_=st_^1; a_=arg&0x0f; updateZero(a_); break;
        }
        case 0x1f: a_ |= readData(u8(effectiveAddress())); updateZero(a_); st_=zf_^1; break;
        case 0x20:
            arg=readR(y_>>2); writeR(y_>>2,u8(arg | (1u<<(y_&3)))); st_=1; break;
        case 0x21: cf_=1; st_=1; break;
        case 0x22:
            arg=readR(y_>>2); writeR(y_>>2,u8(arg & ~(1u<<(y_&3)))); st_=1; break;
        case 0x23: cf_=0; st_=1; break;
        case 0x24: arg=readR(y_>>2); st_=(arg&(1u<<(y_&3)))?0:1; break;
        case 0x25: st_=if_^1; break;
        case 0x26: st_=vf_^1; vf_=0; break;
        case 0x27: st_=sf_^1; if (sf_) { if (sb_count_>=1000 && ((pio_&0x30)==0x20)) serial_enabled_=true; sb_count_=0; } sf_=0; break;
        case 0x28: st_=cf_^1; break;
        case 0x29: st_=zf_^1; break;
        case 0x2a: writeData(u8(effectiveAddress()),sb_); updateZero(sb_); st_=1; break;
        case 0x2b: sb_=readData(u8(effectiveAddress())); updateZero(sb_); st_=1; break;
        case 0x2c:
            si_=u8((si_-1)&3); pc_=u8(sp_[si_]&0x3f); pa_=u8((sp_[si_]>>6)&0x1f); st_=1; break;
        case 0x2d: a_=u8((~a_)+1); a_&=0x0f; updateStZero(a_); break;
        case 0x2e:
            arg=readData(u8(effectiveAddress())); arg=u8(arg-a_); updateCarry(arg); arg&=0x0f; updateStZero(arg); zf_=st_^1; break;
        case 0x2f: a_^=readData(u8(effectiveAddress())); updateStZero(a_); zf_=st_^1; break;
        case 0x30: case 0x31: case 0x32: case 0x33:
            arg=readData(u8(effectiveAddress())); writeData(u8(effectiveAddress()),u8(arg|(1u<<(opcode&3)))); st_=1; break;
        case 0x34: case 0x35: case 0x36: case 0x37:
            arg=readData(u8(effectiveAddress())); writeData(u8(effectiveAddress()),u8(arg&~(1u<<(opcode&3)))); st_=1; break;
        case 0x38: case 0x39: case 0x3a: case 0x3b:
            arg=readData(u8(effectiveAddress())); st_=(arg&(1u<<(opcode&3)))?0:1; break;
        case 0x3c:
            in_irq_=false; si_=u8((si_-1)&3); pc_=u8(sp_[si_]&0x3f); pa_=u8((sp_[si_]>>6)&0x1f);
            st_=u8((sp_[si_]>>13)&1); zf_=u8((sp_[si_]>>14)&1); cf_=u8((sp_[si_]>>15)&1); break;
        case 0x3d:
            pa_=readProgram(pc())&0x1f; pc_=u8(a_*4); ++oc; st_=1; break;
        case 0x3e:
            enablePIO(u8(pio_ | readProgram(pc()))); incrementPC(); ++oc; st_=1; break;
        case 0x3f:
            enablePIO(u8(pio_ & ~readProgram(pc()))); incrementPC(); ++oc; st_=1; break;
        case 0x40: case 0x41: case 0x42: case 0x43:
            arg=readR(0); writeR(0,u8(arg|(1u<<(opcode&3)))); st_=1; break;
        case 0x44: case 0x45: case 0x46: case 0x47:
            arg=readR(0); writeR(0,u8(arg&~(1u<<(opcode&3)))); st_=1; break;
        case 0x48: case 0x49: case 0x4a: case 0x4b:
            arg=readR(2); st_=(arg&(1u<<(opcode&3)))?0:1; break;
        case 0x4c: case 0x4d: case 0x4e: case 0x4f:
            st_=(a_&(1u<<(opcode&3)))?0:1; break;
        case 0x50: case 0x51: case 0x52: case 0x53:
            arg=readData(opcode&3); writeData(opcode&3,a_); a_=arg; updateZero(a_); st_=1; break;
        case 0x54: case 0x55: case 0x56: case 0x57:
            arg=readData(u8((opcode&3)+4)); writeData(u8((opcode&3)+4),y_); y_=arg; updateZero(y_); st_=1; break;
        case 0x58: case 0x59: case 0x5a: case 0x5b:
        case 0x5c: case 0x5d: case 0x5e: case 0x5f:
            x_=opcode&7; updateZero(x_); st_=1; break;
        case 0x60: case 0x61: case 0x62: case 0x63:
        case 0x64: case 0x65: case 0x66: case 0x67:
            arg=readProgram(pc()); incrementPC(); ++oc;
            if (st_) { sp_[si_]=pc(); si_=u8((si_+1)&3); pc_=arg&0x3f; pa_=u8(((opcode&7)<<2)|(arg>>6)); }
            st_=1; break;
        case 0x68: case 0x69: case 0x6a: case 0x6b:
        case 0x6c: case 0x6d: case 0x6e: case 0x6f:
            arg=readProgram(pc()); incrementPC(); ++oc;
            if (st_) { pc_=arg&0x3f; pa_=u8(((opcode&7)<<2)|(arg>>6)); }
            st_=1; break;
        case 0x70: case 0x71: case 0x72: case 0x73:
        case 0x74: case 0x75: case 0x76: case 0x77:
        case 0x78: case 0x79: case 0x7a: case 0x7b:
        case 0x7c: case 0x7d: case 0x7e: case 0x7f: {
            int v=int(a_)+int(opcode&0x0f); updateStCarry(v); cf_=st_^1; a_=u8(v&0x0f); updateZero(a_); break;
        }
        case 0x80: case 0x81: case 0x82: case 0x83:
        case 0x84: case 0x85: case 0x86: case 0x87:
        case 0x88: case 0x89: case 0x8a: case 0x8b:
        case 0x8c: case 0x8d: case 0x8e: case 0x8f:
            y_=opcode&0x0f; updateZero(y_); st_=1; break;
        case 0x90: case 0x91: case 0x92: case 0x93:
        case 0x94: case 0x95: case 0x96: case 0x97:
        case 0x98: case 0x99: case 0x9a: case 0x9b:
        case 0x9c: case 0x9d: case 0x9e: case 0x9f:
            a_=opcode&0x0f; updateZero(a_); st_=1; break;
        case 0xa0: case 0xa1: case 0xa2: case 0xa3:
        case 0xa4: case 0xa5: case 0xa6: case 0xa7:
        case 0xa8: case 0xa9: case 0xaa: case 0xab:
        case 0xac: case 0xad: case 0xae: case 0xaf:
            arg=u8((opcode&0x0f)-y_); updateCarry(arg); arg&=0x0f; updateStZero(arg); zf_=st_^1; break;
        case 0xb0: case 0xb1: case 0xb2: case 0xb3:
        case 0xb4: case 0xb5: case 0xb6: case 0xb7:
        case 0xb8: case 0xb9: case 0xba: case 0xbb:
        case 0xbc: case 0xbd: case 0xbe: case 0xbf:
            arg=u8((opcode&0x0f)-a_); updateCarry(arg); arg&=0x0f; updateStZero(arg); zf_=st_^1; break;
        default:
            if (st_) pc_=opcode&0x3f;
            st_=1;
            break;
    }

    return burnCycles(oc);
}

} // namespace board_xevious
