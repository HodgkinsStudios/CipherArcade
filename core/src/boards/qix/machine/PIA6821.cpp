#include "PIA6821.h"

namespace board_qix {

PIA6821::PIA6821()
    : ora_(0), orb_(0), ddra_(0), ddrb_(0), cra_(0), crb_(0),
      porta_input_override_(0), portb_tristate_(0), ca1_(true), cb1_(false), ca2_(true), cb2_(false),
      irqa1_(false), irqb1_(false), irqa2_(false), irqb2_(false),
      ca2_handshake_low_(false), cb2_handshake_low_(false) {
    reset();
}

void PIA6821::reset() {
    ora_ = orb_ = ddra_ = ddrb_ = cra_ = crb_ = 0;
    // The 6821 comes out of reset with CA1/CA2 high.  Keeping this state is
    // important to Qix because two PIAs use CA2->CA1 as the sound handshake.
    ca1_ = true;
    cb1_ = false;
    ca2_ = true;
    cb2_ = false;
    irqa1_ = irqb1_ = irqa2_ = irqb2_ = false;
    ca2_handshake_low_ = cb2_handshake_low_ = false;
    // Port A has internal pull-ups; port B is tri-stated and resolves through
    // the board-specific TS value.  Propagate those reset pin levels to the
    // attached hardware just as the real 6821 does.
    if (write_a_) write_a_(0xff);
    if (write_b_) write_b_(portb_tristate_);
    if (ca2_out_) ca2_out_(ca2_);
    if (cb2_out_) cb2_out_(cb2_);
    updateIRQ();
}

bool PIA6821::edgeTriggers(u8 control, bool oldState, bool newState) const {
    return (control & 0x02) ? (!oldState && newState) : (oldState && !newState);
}

void PIA6821::releaseHandshakeOnC1(bool portA) {
    u8 control = portA ? cra_ : crb_;
    if ((control & 0x38) != 0x20) return; // output handshake mode only

    bool& heldLow = portA ? ca2_handshake_low_ : cb2_handshake_low_;
    bool& line = portA ? ca2_ : cb2_;
    Line& callback = portA ? ca2_out_ : cb2_out_;
    if (heldLow) {
        heldLow = false;
        if (!line) {
            line = true;
            if (callback) callback(true);
        }
    }
}

void PIA6821::setCA1(bool state) {
    if (state != ca1_ && edgeTriggers(cra_, ca1_, state)) {
        irqa1_ = true;
        releaseHandshakeOnC1(true);
    }
    ca1_ = state;
    updateIRQ();
}

void PIA6821::setCB1(bool state) {
    if (state != cb1_ && edgeTriggers(crb_, cb1_, state)) {
        irqb1_ = true;
        // Motorola 6821 port B differs subtly from port A in C1-reset
        // handshake mode: CB2 is restored when the port-B data register is
        // subsequently read (which clears IRQB1), not immediately on CB1.
    }
    cb1_ = state;
    updateIRQ();
}

void PIA6821::setCA2(bool state) {
    // External C2 transitions only feed the interrupt latch while C2 is an
    // input.  Bit 4 selects the active edge, matching the Motorola 6821.
    if (!(cra_ & 0x20) && state != ca2_ &&
        ((cra_ & 0x10) ? (!ca2_ && state) : (ca2_ && !state)))
        irqa2_ = true;
    ca2_ = state;
    updateIRQ();
}

void PIA6821::setCB2(bool state) {
    if (!(crb_ & 0x20) && state != cb2_ &&
        ((crb_ & 0x10) ? (!cb2_ && state) : (cb2_ && !state)))
        irqb2_ = true;
    cb2_ = state;
    updateIRQ();
}

void PIA6821::updateIRQ() {
    const bool a1 = irqa1_ && (cra_ & 0x01);
    const bool b1 = irqb1_ && (crb_ & 0x01);
    const bool a2 = irqa2_ && !(cra_ & 0x20) && (cra_ & 0x08);
    const bool b2 = irqb2_ && !(crb_ & 0x20) && (crb_ & 0x08);
    if (irq_out_) irq_out_(a1 || b1 || a2 || b2);
}

void PIA6821::updateC2(bool portA) {
    const u8 control = portA ? cra_ : crb_;
    if (!(control & 0x20)) return; // C2 configured as input

    const int mode = (control >> 3) & 7;
    const bool newLine = mode != 6; // modes 4/5 idle high, 6 low, 7 high
    bool& line = portA ? ca2_ : cb2_;
    bool& heldLow = portA ? ca2_handshake_low_ : cb2_handshake_low_;
    Line& callback = portA ? ca2_out_ : cb2_out_;
    heldLow = false;
    if (newLine != line) {
        line = newLine;
        if (callback) callback(line);
    }
}

void PIA6821::strobeC2(bool portA) {
    const u8 control = portA ? cra_ : crb_;
    const int mode = (control >> 3) & 7;
    if (!(control & 0x20) || (mode != 4 && mode != 5)) return;

    bool& line = portA ? ca2_ : cb2_;
    bool& heldLow = portA ? ca2_handshake_low_ : cb2_handshake_low_;
    Line& callback = portA ? ca2_out_ : cb2_out_;
    if (line) {
        line = false;
        if (callback) callback(false);
    }

    if (mode == 4) {
        heldLow = true; // released by the selected C1 edge
    } else {
        // E-reset/pulse mode.  At instruction-level granularity the pulse is
        // represented by a low/high callback pair during the bus access.
        line = true;
        if (callback) callback(true);
    }
}

u8 PIA6821::readPort(bool portA) {
    const u8 control = portA ? cra_ : crb_;
    const u8 ddr = portA ? ddra_ : ddrb_;
    const u8 output = portA ? ora_ : orb_;
    const u8 input = portA ? (read_a_ ? read_a_() : u8(0xff))
                           : (read_b_ ? read_b_() : u8(0x00));

    if (!(control & 0x04)) return ddr;

    if (portA) {
        irqa1_ = irqa2_ = false;
    } else {
        // In CB2 write-strobe/C1-reset mode, the active CB1 edge first sets
        // IRQB1; reading port B clears IRQB1 and is the event that releases
        // CB2 high again.  This matches the 6821 rather than treating A/B
        // handshakes symmetrically.
        if (irqb1_ && (crb_ & 0x20) && !(crb_ & 0x10) && !(crb_ & 0x08)) {
            cb2_handshake_low_ = false;
            if (!cb2_) {
                cb2_ = true;
                if (cb2_out_) cb2_out_(true);
            }
        }
        irqb1_ = irqb2_ = false;
    }
    updateIRQ();

    u8 value = u8((output & ddr) | (input & u8(~ddr)));
    if (portA)
        value = u8((value & u8(~porta_input_override_)) | (input & porta_input_override_));

    // CA2 output handshaking is initiated by a data-register read; CB2 output
    // handshaking is initiated by a data-register write.
    if (portA) strobeC2(true);
    return value;
}

void PIA6821::writePort(bool portA, u8 value) {
    u8& control = portA ? cra_ : crb_;
    u8& ddr = portA ? ddra_ : ddrb_;
    u8& output = portA ? ora_ : orb_;

    if (!(control & 0x04)) {
        if (ddr != value) {
            ddr = value;
            // The external pins change when the DDR changes even when the
            // output latch itself did not.  Real 6821 implementations notify
            // attached hardware on that transition; Qix relies on this for
            // clean sound/coin-control initialization.
            WritePort& callback = portA ? write_a_ : write_b_;
            if (callback) {
                if (portA) {
                    const u8 input = read_a_ ? read_a_() : u8(0xff);
                    u8 pins = u8((ora_ & ddra_) | (input & u8(~ddra_)));
                    pins = u8((pins & u8(~porta_input_override_)) | (input & porta_input_override_));
                    callback(pins);
                } else {
                    callback(u8((orb_ & ddrb_) | (portb_tristate_ & u8(~ddrb_))));
                }
            }
        }
        return;
    }

    output = value;
    WritePort& callback = portA ? write_a_ : write_b_;
    if (callback) {
        if (portA) {
            const u8 inputPins = read_a_ ? read_a_() : u8(0xff);
            u8 pins = u8((output & ddr) | (inputPins & u8(~ddr)));
            pins = u8((pins & u8(~porta_input_override_)) | (inputPins & porta_input_override_));
            callback(pins);
        } else {
            callback(u8((output & ddr) | (portb_tristate_ & u8(~ddr))));
        }
    }
    if (!portA) strobeC2(false);
}

u8 PIA6821::read(u8 reg) {
    switch (reg & 3) {
        case 0: return readPort(true);
        case 1: return u8((cra_ & 0x3f) | ((irqa2_ && !(cra_ & 0x20)) ? 0x40 : 0) | (irqa1_ ? 0x80 : 0));
        case 2: return readPort(false);
        default:return u8((crb_ & 0x3f) | ((irqb2_ && !(crb_ & 0x20)) ? 0x40 : 0) | (irqb1_ ? 0x80 : 0));
    }
}

void PIA6821::write(u8 reg, u8 value) {
    switch (reg & 3) {
        case 0:
            writePort(true, value);
            break;
        case 1: {
            const bool wasOutput = (cra_ & 0x20) != 0;
            cra_ = value & 0x3f;
            if (wasOutput && !(cra_ & 0x20)) {
                // CA2 is internally pulled high when returned to input mode.
                ca2_handshake_low_ = false;
                ca2_ = true;
                if (ca2_out_) ca2_out_(true);
            } else {
                updateC2(true);
            }
            updateIRQ();
            break;
        }
        case 2:
            writePort(false, value);
            break;
        case 3: {
            const bool wasOutput = (crb_ & 0x20) != 0;
            crb_ = value & 0x3f;
            if (wasOutput && !(crb_ & 0x20)) {
                // Port B's C2 pin is three-state in input mode.  The Qix
                // cross-connected sound handshakes see the board pull-up.
                cb2_handshake_low_ = false;
                cb2_ = true;
                if (cb2_out_) cb2_out_(true);
            } else {
                updateC2(false);
            }
            updateIRQ();
            break;
        }
    }
}

} // namespace board_qix
