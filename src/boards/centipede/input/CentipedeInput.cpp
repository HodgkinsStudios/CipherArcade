// Created by Jacob Hodgkins
#include "CentipedeInput.h"

#include <algorithm>
#include <cstring>

namespace board_centipede {
namespace {

int clampQueuedDelta(long long value) {
    // Prevent pathological host input/event corruption from overflowing an
    // int while still allowing several seconds of queued high-speed motion.
    const long long limit = 1LL << 20;
    if (value > limit) return static_cast<int>(limit);
    if (value < -limit) return static_cast<int>(-limit);
    return static_cast<int>(value);
}

int directionFrom(bool negative, bool positive) {
    if (negative == positive) return 0;
    return negative ? -1 : 1;
}

} // namespace

CentipedeInput::CentipedeInput() { reset(); }

void CentipedeInput::reset() {
    // Cabinet reset clears live switches and the trackball counters but not
    // physical DIP settings. Preserve cabinet selection for the same reason.
    const bool cocktail = state_.cocktail_cabinet;
    std::memset(&state_, 0, sizeof(state_));
    state_.cocktail_cabinet = cocktail;
    clearTrackballCounters();
}

void CentipedeInput::releaseMomentaryInputs() {
    const bool cocktail = state_.cocktail_cabinet;
    std::memset(&state_, 0, sizeof(state_));
    state_.cocktail_cabinet = cocktail;
    std::memset(digital_phase_, 0, sizeof(digital_phase_));
    std::memset(digital_direction_, 0, sizeof(digital_direction_));
    std::memset(queued_delta_, 0, sizeof(queued_delta_));
}

void CentipedeInput::addTrackballDelta(int dx, int dy, bool player1) {
    const int base = player1 ? 0 : 2;
    pos_[base] = static_cast<u8>(pos_[base] + dx);
    pos_[base + 1] = static_cast<u8>(pos_[base + 1] + dy);
}

void CentipedeInput::queueTrackballDelta(int dx, int dy, bool player1) {
    const int base = player1 ? 0 : 2;
    queued_delta_[base] = clampQueuedDelta(static_cast<long long>(queued_delta_[base]) + dx);
    queued_delta_[base + 1] = clampQueuedDelta(static_cast<long long>(queued_delta_[base + 1]) + dy);
}

void CentipedeInput::clearTrackballCounters() {
    std::memset(pos_, 0, sizeof(pos_));
    std::memset(old_, 0, sizeof(old_));
    std::memset(sign_, 0, sizeof(sign_));
    std::memset(digital_phase_, 0, sizeof(digital_phase_));
    std::memset(digital_direction_, 0, sizeof(digital_direction_));
    std::memset(queued_delta_, 0, sizeof(queued_delta_));
}

void CentipedeInput::advanceDigitalAxis(int axis, int direction) {
    if (direction == 0) {
        digital_phase_[axis] = 0;
        digital_direction_[axis] = 0;
        return;
    }

    // Do not carry a fractional pulse from the opposite direction through a
    // reversal. A physical trackball changes direction from its current pulse.
    if (digital_direction_[axis] != 0 && digital_direction_[axis] != direction)
        digital_phase_[axis] = 0;
    digital_direction_[axis] = direction;

    digital_phase_[axis] += direction * DigitalCountsPerFrame;
    const int pulses = digital_phase_[axis] / SlicesPerFrame;
    digital_phase_[axis] -= pulses * SlicesPerFrame;
    pos_[axis] = static_cast<u8>(pos_[axis] + pulses);
}

void CentipedeInput::drainQueuedAxis(int axis) {
    int step = queued_delta_[axis];
    if (step > MaxQueuedCountsPerSlice) step = MaxQueuedCountsPerSlice;
    if (step < -MaxQueuedCountsPerSlice) step = -MaxQueuedCountsPerSlice;
    queued_delta_[axis] -= step;
    pos_[axis] = static_cast<u8>(pos_[axis] + step);
}

void CentipedeInput::advanceControlSlice() {
    // These signs match the Centipede driver ports after PORT_REVERSE is
    // applied. They are intentionally player-specific for the cocktail axes.
    const int p1x = directionFrom(state_.p1_right, state_.p1_left); // L +, R -
    const int p1y = directionFrom(state_.p1_up, state_.p1_down);    // U -, D +
    const int p2x = directionFrom(state_.p2_left, state_.p2_right); // L -, R +
    const int p2y = directionFrom(state_.p2_down, state_.p2_up);    // U +, D -

    advanceDigitalAxis(0, p1x);
    advanceDigitalAxis(1, p1y);
    advanceDigitalAxis(2, p2x);
    advanceDigitalAxis(3, p2y);

    for (int axis = 0; axis < 4; ++axis) drainQueuedAxis(axis);
}

u8 CentipedeInput::readTrackball(int axis, bool flip, u8 switches) {
    const int idx = axis + (flip ? 2 : 0);
    const u8 newpos = pos_[idx];
    if (newpos != old_[idx]) {
        sign_[idx] = static_cast<u8>(newpos - old_[idx]) & 0x80;
        old_[idx] = newpos;
    }
    return static_cast<u8>((switches & 0x70) | (old_[idx] & 0x0f) | sign_[idx]);
}

u8 CentipedeInput::readIN0(bool vblank, bool flip) {
    u8 switches = 0x20; // service/test is active low
    if (state_.service_test) switches &= static_cast<u8>(~0x20);
    if (state_.cocktail_cabinet) switches |= 0x10;
    if (vblank) switches |= 0x40;
    return readTrackball(0, flip, switches);
}

u8 CentipedeInput::readIN1() const {
    u8 value = 0xff;
    if (state_.start1) value &= static_cast<u8>(~0x01);
    if (state_.start2) value &= static_cast<u8>(~0x02);
    if (state_.p1_fire) value &= static_cast<u8>(~0x04);
    if (state_.p2_fire) value &= static_cast<u8>(~0x08);
    if (state_.tilt) value &= static_cast<u8>(~0x10);
    if (state_.coin1) value &= static_cast<u8>(~0x20);
    if (state_.coin2) value &= static_cast<u8>(~0x40);
    if (state_.service1) value &= static_cast<u8>(~0x80);
    return value;
}

u8 CentipedeInput::readIN2(bool flip) {
    return readTrackball(1, flip, 0x00);
}

u8 CentipedeInput::readIN3() const {
    u8 value = 0xff;
    if (state_.p2_down) value &= static_cast<u8>(~0x01);
    if (state_.p2_up) value &= static_cast<u8>(~0x02);
    if (state_.p2_right) value &= static_cast<u8>(~0x04);
    if (state_.p2_left) value &= static_cast<u8>(~0x08);
    if (state_.p1_up) value &= static_cast<u8>(~0x10);
    if (state_.p1_down) value &= static_cast<u8>(~0x20);
    if (state_.p1_left) value &= static_cast<u8>(~0x40);
    if (state_.p1_right) value &= static_cast<u8>(~0x80);
    return value;
}

} // namespace board_centipede
