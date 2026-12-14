#pragma once
// Created by Jacob Hodgkins
// Firmware-driven Namco 50XX/51XX/54XX plus the discrete 06XX bus controller.

#include "../core/Types.h"
#include "../cpu/MB88xx.h"
#include <array>
#include <functional>
#include <vector>

namespace board_xevious {
class XeviousInput;
class XeviousAudio;

class XeviousCustomIO {
public:
    XeviousCustomIO();

    bool installFirmware(const std::vector<u8>& fw50,
                         const std::vector<u8>& fw51,
                         const std::vector<u8>& fw54);
    void attach(XeviousInput* input, XeviousAudio* audio, std::function<void()> mainNmi);

    void machineReset();
    void setResetLine(bool asserted);

    // Advance by main-Z80 T-states (3.072 MHz).  All three custom MCUs are
    // clocked at 1.536 MHz and internally divide by six => one MCU cycle per
    // 12 main-Z80 T-states.
    void advanceMainTStates(int tstates);

    void vblank(bool state);

    u8 control() const { return control_; }
    void writeControl(u8 value);
    u8 readData() const;
    void writeData(u8 value);

    u16 pc50() const { return mcu50_.pc(); }
    u16 pc51() const { return mcu51_.pc(); }
    u16 pc54() const { return mcu54_.pc(); }
    u8 output50() const { return port50_; }
    u8 output51() const { return port51_; }
    u8 output51P() const { return port51_p_; }
    std::array<u8,3> output54() const { return out54_; }
    u64 output54Writes() const { return out54_writes_; }
    u8 output54SeenMask() const { return out54_seen_mask_; }
    u64 boardTStates() const { return board_tstates_; }

private:
    MB88xx mcu50_{MB88xx::Model::MB8842};
    MB88xx mcu51_{MB88xx::Model::MB8843};
    MB88xx mcu54_{MB88xx::Model::MB8844};

    XeviousInput* input_=nullptr;
    XeviousAudio* audio_=nullptr;
    std::function<void()> main_nmi_;

    u8 rw50_=0, cmd50_=0, port50_=0;
    u8 rw51_=0, port51_=0, port51_p_=0;
    u8 cmd54_=0;
    std::array<u8,3> out54_{{0,0,0}};
    u64 out54_writes_=0;
    u8 out54_seen_mask_=0;

    u8 control_=0;
    bool timer_state_=false;
    bool read_stretch_=false;
    bool held_reset_=true;
    u64 board_tstates_=0;
    u64 next_edge_tstate_=0;
    u64 half_period_tstates_=0;
    int mcu_clock_remainder_=0;
    std::array<int,3> mcu_cycle_balance_{{0,0,0}};

    void configureCallbacks();
    void advanceMcuTime(u64 mainTStates);
    void runMcuBudget(MB88xx& core, int index, int cycles);
    void clock06Edge();
    void setChipSelect(int channel, bool asserted);
    void setRw(int channel, bool read);
};

} // namespace board_xevious
