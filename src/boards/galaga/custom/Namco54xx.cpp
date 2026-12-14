// Created by Jacob Hodgkins
#include "Namco54xx.h"

namespace board_galaga {

Namco54xx::Namco54xx() : cpu_(MB88xx::Model::MB8844) {
    cpu_.setReadK([this]() -> u8 { return static_cast<u8>((command_ >> 4) & 0x0f); });
    cpu_.setReadR([this](int n) -> u8 { return n == 0 ? static_cast<u8>(command_ & 0x0f) : 0; });
    cpu_.setWriteO([this](u8 data, u8 mask) {
        bool changed=false;
        if (mask == 0x0f) { const u8 v=static_cast<u8>(data&0x0f); changed=(v!=out0_); out0_=v; }
        else if (mask == 0xf0) { const u8 v=static_cast<u8>((data>>4)&0x0f); changed=(v!=out1_); out1_=v; }
        ++dac_writes_; if (out0_ || out1_ || out2_) ++nonzero_dac_writes_;
        // Rewriting the same 4-bit DAC level has no electrical effect. Keep
        // hardware write counters exact but avoid an unnecessary host callback.
        if(changed)publish();
    });
    cpu_.setWriteR([this](int n, u8 data) {
        if (n == 1) {
            const u8 v=static_cast<u8>(data&0x0f);const bool changed=(v!=out2_);out2_=v;
            ++dac_writes_; if (out0_ || out1_ || out2_) ++nonzero_dac_writes_;
            if(changed)publish();
        }
    });
}

void Namco54xx::publish() {
    if (output_) output_(out0_, out1_, out2_);
}

void Namco54xx::resetLine(bool released) {
    cpu_.setResetLine(!released);
    if (!released) {
        command_ = 0;
        out0_ = out1_ = out2_ = 0;
        dac_writes_ = nonzero_dac_writes_ = 0;
        cpu_.setIrqLine(false);
        publish();
    }
}

} // namespace board_galaga
