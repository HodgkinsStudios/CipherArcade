// Created by Jacob Hodgkins
#include "XeviousCustomIO.h"
#include "../input/XeviousInput.h"
#include "../audio/XeviousAudio.h"
#include <cstddef>

namespace {
// 06XX raw clock = 48 kHz.  At a 3.072 MHz main-Z80 clock this is 64
// T-states per raw period.  The original divider is free-running; the first
// callback after a control write lands roughly one quarter raw period later
// in the board/bus timing model used here.  This phase is important to the
// Xevious protection exchange; it is a clock-phase model, not an HLE reply.
constexpr board_xevious::u64 k06RawClockTStates = 64;
constexpr board_xevious::u64 k06FirstEdgeDelayTStates = 16;
}

namespace board_xevious {

XeviousCustomIO::XeviousCustomIO() {
    configureCallbacks();
    machineReset();
}

void XeviousCustomIO::configureCallbacks() {
    // Namco 50XX (MB8842): command high/low nibbles on K/R0; R2 is R/W.
    mcu50_.setReadK([this](){ return u8(cmd50_ >> 4); });
    mcu50_.setReadR(0,[this](){ return u8(cmd50_ & 0x0f); });
    mcu50_.setReadR(2,[this](){ return u8(rw50_ & 1); });
    mcu50_.setWriteO([this](u8 value,u8){ port50_=value; });

    // Namco 51XX (MB8843): K receives R/W plus low three command bits.
    mcu51_.setReadK([this](){ return u8(((rw51_ & 1) << 3) | (port51_ & 0x07)); });
    mcu51_.setReadR(0,[this](){ return input_ ? u8(input_->readIN0() & 0x0f) : u8(0x0f); });
    mcu51_.setReadR(1,[this](){ return input_ ? u8((input_->readIN0() >> 4) & 0x0f) : u8(0x0f); });
    mcu51_.setReadR(2,[this](){ return input_ ? u8(input_->readIN1() & 0x0f) : u8(0x0f); });
    mcu51_.setReadR(3,[this](){ return input_ ? u8((input_->readIN1() >> 4) & 0x0f) : u8(0x0f); });
    mcu51_.setWriteO([this](u8 value,u8){ port51_=value; });
    mcu51_.setWriteP([this](u8 value){ port51_p_=value & 0x0f; });

    // Namco 54XX (MB8844): command is K/R0; O low/high and R1 are the
    // three 4-bit outputs feeding the board's discrete analog network.
    mcu54_.setReadK([this](){ return u8(cmd54_ >> 4); });
    mcu54_.setReadR(0,[this](){ return u8(cmd54_ & 0x0f); });
    mcu54_.setWriteO([this](u8 value,u8 mask){
        int channel=-1;
        if (mask == 0x0f) { out54_[0]=value & 0x0f; channel=0; }
        else if (mask == 0xf0) { out54_[1]=(value >> 4) & 0x0f; channel=1; }
        if (channel >= 0) {
            ++out54_writes_;
            if (out54_[std::size_t(channel)]) out54_seen_mask_ |= u8(1u << channel);
        }
        if (audio_) audio_->set54xxOutputs(out54_[0],out54_[1],out54_[2]);
    });
    mcu54_.setWriteR(1,[this](u8 value){
        out54_[2]=value & 0x0f;
        ++out54_writes_;
        if (out54_[2]) out54_seen_mask_ |= 0x04;
        if (audio_) audio_->set54xxOutputs(out54_[0],out54_[1],out54_[2]);
    });
}

bool XeviousCustomIO::installFirmware(const std::vector<u8>& fw50,
                                      const std::vector<u8>& fw51,
                                      const std::vector<u8>& fw54) {
    return mcu50_.loadProgram(fw50) && mcu51_.loadProgram(fw51) && mcu54_.loadProgram(fw54);
}

void XeviousCustomIO::attach(XeviousInput* input, XeviousAudio* audio, std::function<void()> mainNmi) {
    input_=input;
    audio_=audio;
    main_nmi_=mainNmi;
    if (audio_) audio_->set54xxOutputs(out54_[0],out54_[1],out54_[2]);
}

void XeviousCustomIO::machineReset() {
    rw50_=cmd50_=port50_=0;
    rw51_=port51_=port51_p_=0;
    cmd54_=0;
    out54_.fill(0);
    out54_writes_=0;
    out54_seen_mask_=0;
    control_=0;
    timer_state_=false;
    read_stretch_=false;
    held_reset_=true;
    board_tstates_=0;
    next_edge_tstate_=0;
    half_period_tstates_=0;
    mcu_clock_remainder_=0;
    mcu_cycle_balance_.fill(0);
    mcu50_.reset(); mcu51_.reset(); mcu54_.reset();
    mcu50_.setIrq(false); mcu51_.setIrq(false); mcu54_.setIrq(false);
    if (audio_) audio_->set54xxOutputs(0,0,0);
}

void XeviousCustomIO::setResetLine(bool asserted) {
    if (held_reset_ == asserted) return;
    held_reset_=asserted;
    if (asserted) {
        mcu50_.reset(); mcu51_.reset(); mcu54_.reset();
        mcu50_.setIrq(false); mcu51_.setIrq(false); mcu54_.setIrq(false);
        mcu_cycle_balance_.fill(0);
        // The external 1.536 MHz MCU clock remains free-running while RESET
        // is asserted, so preserve mcu_clock_remainder_ (its phase).
        // MB88xx RESET does not clear the O-port output latch in the
        // reference device model.  Preserve the 54XX DAC output levels here
        // just as the 50XX/51XX wrapper latches are preserved.
    }
}

void XeviousCustomIO::runMcuBudget(MB88xx& core, int index, int cycles) {
    int& balance=mcu_cycle_balance_[std::size_t(index)];
    balance += cycles;
    while (balance > 0) {
        int used=core.step();
        if (used <= 0) used=1;
        balance -= used;
    }
}

void XeviousCustomIO::advanceMcuTime(u64 mainTStates) {
    if (!mainTStates) return;
    const u64 total = u64(mcu_clock_remainder_) + mainTStates;
    const int cycles = int(total / 12); // 3.072 MHz / 256 kHz
    mcu_clock_remainder_ = int(total % 12);
    if (held_reset_ || cycles <= 0) return;
    runMcuBudget(mcu50_,0,cycles);
    runMcuBudget(mcu51_,1,cycles);
    runMcuBudget(mcu54_,2,cycles);
}

void XeviousCustomIO::advanceMainTStates(int tstates) {
    if (tstates <= 0) return;
    const u64 target=board_tstates_ + u64(tstates);
    while (next_edge_tstate_ && next_edge_tstate_ <= target) {
        advanceMcuTime(next_edge_tstate_ - board_tstates_);
        board_tstates_=next_edge_tstate_;
        clock06Edge();
        if (next_edge_tstate_) next_edge_tstate_ += half_period_tstates_;
    }
    advanceMcuTime(target - board_tstates_);
    board_tstates_=target;
}

void XeviousCustomIO::setRw(int channel, bool read) {
    if (channel==0) rw51_=read?1:0;
    else if (channel==2) rw50_=read?1:0;
}

void XeviousCustomIO::setChipSelect(int channel, bool asserted) {
    if (held_reset_) asserted=false;
    if (channel==0) mcu51_.setIrq(asserted);
    else if (channel==2) mcu50_.setIrq(asserted);
    else if (channel==3) mcu54_.setIrq(asserted);
}

void XeviousCustomIO::clock06Edge() {
    timer_state_=!timer_state_;
    if (timer_state_) {
        const bool read=(control_ & 0x10)!=0;
        for (int ch=0; ch<4; ++ch) setRw(ch,read);
        if (!read_stretch_ && main_nmi_) main_nmi_();
    }
    read_stretch_=false;
    for (int ch=0; ch<4; ++ch)
        setChipSelect(ch, ((control_ >> ch)&1) && timer_state_);
}

void XeviousCustomIO::writeControl(u8 value) {
    control_=value;
    if ((control_ & 0xe0)==0) {
        next_edge_tstate_=0;
        half_period_tstates_=0;
        timer_state_=false;
        read_stretch_=false;
        for (int ch=0; ch<4; ++ch) setChipSelect(ch,false);
        return; // R/W intentionally remains latched, like the 06XX hardware.
    }

    read_stretch_=(control_ & 0x10)!=0;
    const int shifts=(control_ >> 5)&7;
    const u64 divisor=u64(1) << shifts;
    half_period_tstates_=32 * divisor; // callback runs on both 06XX clock edges.

    // Delay the first transition by a quarter raw 06XX clock.  Older MAME
    // used this same board-phase approximation specifically because Xevious
    // is sensitive to the initial divider phase.  If a control write occurs
    // while the divider is already on its asserted/falling half-cycle, wait
    // one additional divided raw period so the next callback remains the
    // correct edge.  Once started, all following edges use the exact
    // programmed half-period above.
    u64 delay=k06FirstEdgeDelayTStates;
    if (timer_state_) delay += k06RawClockTStates * divisor;
    next_edge_tstate_=board_tstates_+delay;
}

u8 XeviousCustomIO::readData() const {
    if (!(control_ & 0x10)) return 0;
    u8 result=0xff;
    if (control_ & 0x01) result &= port51_;
    // channel 1 is unused on Xevious and therefore reads high.
    if (control_ & 0x04) result &= port50_;
    // 54XX is write-only from the 06XX side.
    return result;
}

void XeviousCustomIO::writeData(u8 value) {
    if (control_ & 0x10) return;
    if (control_ & 0x01) port51_=value;
    if (control_ & 0x04) cmd50_=value;
    if (control_ & 0x08) cmd54_=value;
}

void XeviousCustomIO::vblank(bool state) {
    // Namco 51XX wrapper drives MB88XX TC opposite VBLANK; timer increments
    // on the resulting falling edge.
    mcu51_.setTC(!state);
}

} // namespace board_xevious
