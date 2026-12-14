#pragma once
#include "../core/Types.h"
#include <functional>

namespace board_qix {

class PIA6821 {
public:
    using ReadPort = std::function<u8()>;
    using WritePort = std::function<void(u8)>;
    using Line = std::function<void(bool)>;

    PIA6821();
    void reset();
    u8 read(u8 reg);
    void write(u8 reg, u8 value);

    void setReadA(ReadPort f) { read_a_ = f; }
    void setReadB(ReadPort f) { read_b_ = f; }
    void setWriteA(WritePort f) { write_a_ = f; }
    void setWriteB(WritePort f) { write_b_ = f; }
    void setPortAInputOverrideMask(u8 mask) { porta_input_override_ = mask; }
    void setPortBTriStateValue(u8 value) { portb_tristate_ = value; }

    void setCA2Out(Line f) { ca2_out_ = f; if (ca2_out_) ca2_out_(ca2_); }
    void setCB2Out(Line f) { cb2_out_ = f; if (cb2_out_) cb2_out_(cb2_); }
    void setIRQOut(Line f) { irq_out_ = f; updateIRQ(); }

    void setCA1(bool state);
    void setCB1(bool state);
    void setCA2(bool state);
    void setCB2(bool state);

    u8 outputA() const { return ora_; }
    u8 outputB() const { return orb_; }

private:
    u8 ora_, orb_, ddra_, ddrb_, cra_, crb_;
    u8 porta_input_override_, portb_tristate_;
    bool ca1_, cb1_, ca2_, cb2_;
    bool irqa1_, irqb1_, irqa2_, irqb2_;
    bool ca2_handshake_low_, cb2_handshake_low_;
    ReadPort read_a_, read_b_;
    WritePort write_a_, write_b_;
    Line ca2_out_, cb2_out_, irq_out_;

    void updateIRQ();
    void updateC2(bool portA);
    bool edgeTriggers(u8 control, bool oldState, bool newState) const;
    u8 readPort(bool portA);
    void writePort(bool portA, u8 value);
    void strobeC2(bool portA);
    void releaseHandshakeOnC1(bool portA);
};

} // namespace board_qix
