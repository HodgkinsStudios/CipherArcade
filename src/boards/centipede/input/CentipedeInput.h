// Created by Jacob Hodgkins
#pragma once

#include "../core/Types.h"
#include <array>

namespace board_centipede {

struct InputState {
    bool p1_up, p1_down, p1_left, p1_right, p1_fire;
    bool p2_up, p2_down, p2_left, p2_right, p2_fire;
    bool coin1, coin2, start1, start2, service1, service_test, tilt, cocktail_cabinet;
};

class CentipedeInput {
public:
    // MAME's Centipede fields specify KEYDELTA(10) at SENSITIVITY(50), so a
    // held digital direction advances the emulated trackball by five counts
    // per video frame. We distribute those counts over four 240 Hz slices so
    // the real 4-bit hardware counter cannot alias a large once/frame jump.
    static constexpr int DigitalCountsPerFrame = 5;
    static constexpr int SlicesPerFrame = 4;
    static constexpr int MaxQueuedCountsPerSlice = 4;

    CentipedeInput();
    void reset();
    void releaseMomentaryInputs();

    // Advance host-synthesised trackball motion at 240 Hz (4 * 60 Hz). This is
    // separate from board reads: the counter itself still has the original
    // wrap/sign behaviour and may be read by the CPU at any time.
    void advanceControlSlice();

    // Immediate board-level pulse injection (useful for hardware tests).
    void addTrackballDelta(int dx, int dy, bool player1 = true);

    // Host relative devices (mouse, future raw trackballs) enqueue motion so a
    // large OS event is delivered as plausible pulses instead of a single
    // ambiguous jump across the 4-bit hardware counter.
    void queueTrackballDelta(int dx, int dy, bool player1 = true);
    void clearTrackballCounters();

    InputState& state() { return state_; }
    const InputState& state() const { return state_; }

    u8 readDSW1() const { return dsw1_; }
    u8 readDSW2() const { return dsw2_; }
    void setDSW1(u8 v) { dsw1_ = v; }
    void setDSW2(u8 v) { dsw2_ = v; }

    u8 readIN0(bool vblank, bool flip);
    u8 readIN1() const;
    u8 readIN2(bool flip);
    u8 readIN3() const;

private:
    u8 readTrackball(int axis, bool flip, u8 switches);
    void advanceDigitalAxis(int axis, int direction);
    void drainQueuedAxis(int axis);

    InputState state_{};
    u8 dsw1_ = 0x54;
    u8 dsw2_ = 0x02;
    u8 pos_[4]{};
    u8 old_[4]{};
    u8 sign_[4]{};
    int digital_phase_[4]{};
    int digital_direction_[4]{};
    int queued_delta_[4]{};
};

} // namespace board_centipede
