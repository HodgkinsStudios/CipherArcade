#include "SN76489.h"
#include <algorithm>
#include <cmath>

namespace board_mrdo {

SN76489::SN76489() { reset(); }

void SN76489::reset() {
    for (int i = 0; i < 8; ++i) reg_[i] = 0;
    for (int i = 0; i < 4; ++i) {
        period_[i] = (i == 3) ? 0 : 0x400;
        count_[i] = 0;
        output_[i] = 0;
    }
    // SN76489: 15-bit LFSR with feedback at bit 14, taps on bits 0 and 1.
    rng_ = 0x4000;
    output_[3] = static_cast<u8>(rng_ & 1);
    last_register_ = 0;
    divider_ = 15; // internal state advances once per 16 input clocks
    writes_ = 0;

    // Match MAME's SN76489 gain table exactly: MAX_OUTPUT is integer and
    // MAX_OUTPUT / 4 is therefore 8191 before conversion to double.  Each
    // subsequent table entry is truncated, not rounded.
    double level = static_cast<double>(32767 / 4);
    for (int i = 0; i < 15; ++i) {
        volume_[i] = static_cast<int>(level);
        level /= 1.258925412; // 2 dB per attenuation step
    }
    volume_[15] = 0;
}

void SN76489::recomputeTone(int ch) {
    const int r = ch * 2;
    period_[ch] = reg_[r] ? static_cast<int>(reg_[r] & 0x3ff) : 0x400;
    if (ch == 2 && (reg_[6] & 0x03) == 0x03) period_[3] = period_[2] << 1;
}

void SN76489::recomputeNoise() {
    const int n = reg_[6] & 0x07;
    period_[3] = ((n & 3) == 3) ? (period_[2] << 1) : (1 << (5 + (n & 3)));
    // A noise-register write resets the LFSR but does not immediately force
    // the output latch.  The new RNG bit appears on the next noise counter
    // event, matching the SN76489 device behavior.
    rng_ = 0x4000;
}

void SN76489::write(u8 data) {
    ++writes_;
    int r;
    if (data & 0x80) {
        r = (data >> 4) & 7;
        last_register_ = r;
        reg_[r] = static_cast<u16>((reg_[r] & 0x3f0) | (data & 0x0f));
    } else {
        r = last_register_;
    }

    switch (r) {
        case 0: case 2: case 4:
            if ((data & 0x80) == 0)
                reg_[r] = static_cast<u16>((reg_[r] & 0x000f) | ((data & 0x3f) << 4));
            recomputeTone(r >> 1);
            break;
        case 1: case 3: case 5: case 7:
            if ((data & 0x80) == 0)
                reg_[r] = static_cast<u16>((reg_[r] & 0x3f0) | (data & 0x0f));
            break;
        case 6:
            if ((data & 0x80) == 0)
                reg_[r] = static_cast<u16>((reg_[r] & 0x3f0) | (data & 0x0f));
            recomputeNoise();
            break;
    }
}

void SN76489::clockDividerEvent() {
    for (int i = 0; i < 3; ++i) {
        if (--count_[i] <= 0) {
            output_[i] ^= 1;
            count_[i] = period_[i];
        }
    }

    if (--count_[3] <= 0) {
        const bool bit0 = (rng_ & 0x0001) != 0;
        const bool bit1 = (rng_ & 0x0002) != 0;
        const bool white = (reg_[6] & 0x04) != 0;
        const bool feedback = white ? (bit0 != bit1) : bit0;
        rng_ >>= 1;
        if (feedback) rng_ |= 0x4000;
        output_[3] = static_cast<u8>(rng_ & 1);
        count_[3] = period_[3];
    }
}

void SN76489::tickInputClock() {
    tickInputClocks(1);
}

void SN76489::tickInputClocks(int clocks) {
    if (clocks <= 0) return;

    // divider_ stores the number 0..15 used by the original single-clock
    // implementation.  Consume clocks up to the next /16 PSG state edge,
    // then process whole divider periods.  This preserves edge phase exactly
    // while avoiding one function/branch sequence per 4.1 MHz input clock.
    const int toEvent = divider_ + 1;
    if (clocks < toEvent) {
        divider_ -= clocks;
        return;
    }

    clocks -= toEvent;
    clockDividerEvent();
    divider_ = 15;

    while (clocks >= 16) {
        clockDividerEvent();
        clocks -= 16;
    }
    divider_ -= clocks;
}

s16 SN76489::output() const {
    int out = 0;
    for (int ch = 0; ch < 4; ++ch) {
        if (output_[ch]) out += volume_[reg_[ch * 2 + 1] & 0x0f];
    }
    // The original SN76489 output polarity is inverted.
    out = -out;
    out = std::max(-32768, std::min(32767, out));
    return static_cast<s16>(out);
}

} // namespace board_mrdo
