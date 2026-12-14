#include "TetrisAudio.h"
#include "../core/Timing.h"
#include <algorithm>
#include <array>

namespace board_tetris {
namespace {

// POKEY AUDC bits.
constexpr u8 NOTPOLY5   = 0x80;
constexpr u8 POLY4      = 0x40;
constexpr u8 PURE       = 0x20;
constexpr u8 VOLUMEONLY = 0x10;
constexpr u8 VOLUMEMASK = 0x0f;

// POKEY AUDCTL bits.
constexpr u8 POLY9       = 0x80;
constexpr u8 CH1_HICLK   = 0x40;
constexpr u8 CH3_HICLK   = 0x20;
constexpr u8 CH12_JOINED = 0x10;
constexpr u8 CH34_JOINED = 0x08;
constexpr u8 CH1_FILTER  = 0x04;
constexpr u8 CH2_FILTER  = 0x02;
constexpr u8 CLK_15KHZ   = 0x01;

constexpr int DIV_64 = 28;
constexpr int DIV_15 = 114;
constexpr u8 SK_BREAK   = 0x80;
constexpr u8 SK_TWOTONE = 0x08;
constexpr u8 SK_PADDLE  = 0x04;
constexpr u8 SK_RESET   = 0x03;
constexpr u8 IRQ_SEROC  = 0x08;

struct PolynomialTables {
    std::array<u8,15> poly4;
    std::array<u8,31> poly5;
    std::array<u16,511> poly9;
    std::vector<u32> poly17;

    PolynomialTables() : poly17(131071) {
        u32 lfsr = 0;
        for (std::size_t i=0; i<poly4.size(); ++i) {
            lfsr = (lfsr << 1) | (~((lfsr >> 2) ^ (lfsr >> 3)) & 1u);
            poly4[i] = static_cast<u8>(lfsr & 0x0fu);
        }

        lfsr = 0;
        for (std::size_t i=0; i<poly5.size(); ++i) {
            lfsr = (lfsr << 1) | (~((lfsr >> 2) ^ (lfsr >> 4)) & 1u);
            poly5[i] = static_cast<u8>(lfsr & 0x1fu);
        }

        lfsr = 0x1ffu;
        for (std::size_t i=0; i<poly9.size(); ++i) {
            const u32 in = ((lfsr >> 0) ^ (lfsr >> 5)) & 1u;
            lfsr = (lfsr >> 1) | (in << 8);
            poly9[i] = static_cast<u16>(lfsr);
        }

        lfsr = 0x1ffffu;
        for (std::size_t i=0; i<poly17.size(); ++i) {
            const u32 in8 = ((lfsr >> 8) ^ (lfsr >> 13)) & 1u;
            const u32 in = lfsr & 1u;
            lfsr >>= 1;
            lfsr = (lfsr & 0xff7fu) | (in8 << 7);
            lfsr |= (in << 16);
            poly17[i] = lfsr;
        }
    }
};

const PolynomialTables& polys() {
    static const PolynomialTables value;
    return value;
}

} // namespace

PokeyChip::Channel::Channel()
    : audf(0), audc(0), counter(0), borrow(0), output(false), filter_sample(false) {}

void PokeyChip::Channel::resetCounter() {
    counter = static_cast<int>(audf ^ 0xffu);
    borrow = 0;
}

bool PokeyChip::Channel::increment(int borrowDelay) {
    counter = (counter + 1) & 0xff;
    if (counter == 0 && borrow == 0) {
        borrow = borrowDelay;
        return true;
    }
    return false;
}

bool PokeyChip::Channel::checkBorrow() {
    if (borrow <= 0) return false;
    --borrow;
    return borrow == 0;
}

PokeyChip::PokeyChip() { reset(); }

void PokeyChip::reset() {
    channels_ = std::array<Channel,4>();
    for (Channel& c : channels_) c.audc = 0xb0;
    audctl_ = 0;
    skctl_ = 0;
    irqen_ = 0;
    irqst_ = 0x08; // serial-output-complete power-on state
    skstat_ = 0;
    kbcode_ = 0x09;
    serin_ = 0;
    serout_ = 0;
    allpot_ = 0;
    pot_.fill(228);
    pot_counter_ = 0;
    clk28_ = 0;
    clk114_ = 0;
    p4_ = p5_ = p9_ = p17_ = 0;
    level_ = 0;
}

bool PokeyChip::poly4Bit(u32 i)  { return (polys().poly4[i] & 1u) != 0; }
bool PokeyChip::poly5Bit(u32 i)  { return (polys().poly5[i] & 1u) != 0; }
bool PokeyChip::poly9Bit(u32 i)  { return (polys().poly9[i] & 1u) != 0; }
bool PokeyChip::poly17Bit(u32 i) { return (polys().poly17[i] & 1u) != 0; }
u8 PokeyChip::poly9Byte(u32 i)   { return static_cast<u8>(polys().poly9[i] & 0xffu); }
u8 PokeyChip::poly17Byte(u32 i) { return static_cast<u8>((polys().poly17[i] >> 8) & 0xffu); }

void PokeyChip::incrementChannel(int ch, int borrowDelay) {
    static const u8 timerMask[4] = {0x01, 0x02, 0x00, 0x04};
    if (channels_[static_cast<std::size_t>(ch)].increment(borrowDelay)) {
        const u8 mask = timerMask[ch & 3];
        if (mask && (irqen_ & mask)) irqst_ |= mask;
    }
}

void PokeyChip::processChannel(int ch) {
    Channel& c = channels_[static_cast<std::size_t>(ch)];
    if ((c.audc & NOTPOLY5) || poly5Bit(p5_)) {
        if (c.audc & PURE) c.output = !c.output;
        else if (c.audc & POLY4) c.output = poly4Bit(p4_);
        else if (audctl_ & POLY9) c.output = poly9Bit(p9_);
        else c.output = poly17Bit(p17_);
    }
}

void PokeyChip::recomputeLevel() {
    int sum = 0;
    for (const Channel& c : channels_) {
        if ((c.output ^ c.filter_sample) || (c.audc & VOLUMEONLY))
            sum += c.audc & VOLUMEMASK;
    }
    level_ = sum;
}

void PokeyChip::clock() {
    if (skctl_ & SK_RESET) {
        if (++p4_ == 15u) p4_ = 0;
        if (++p5_ == 31u) p5_ = 0;
        if (++p9_ == 511u) p9_ = 0;
        if (++p17_ == 131071u) p17_ = 0;

        bool clk28 = false;
        bool clk114 = false;
        if (++clk28_ >= DIV_64) { clk28_ = 0; clk28 = true; }
        if (++clk114_ >= DIV_15) { clk114_ = 0; clk114 = true; }
        const bool base = (audctl_ & CLK_15KHZ) ? clk114 : clk28;

        if (audctl_ & CH1_HICLK)
            incrementChannel(0, (audctl_ & CH12_JOINED) ? 7 : 4);
        else if (base)
            incrementChannel(0, 1);

        if (audctl_ & CH3_HICLK)
            incrementChannel(2, (audctl_ & CH34_JOINED) ? 7 : 4);
        else if (base)
            incrementChannel(2, 1);

        if (base) {
            if (!(audctl_ & CH12_JOINED)) incrementChannel(1, 1);
            if (!(audctl_ & CH34_JOINED)) incrementChannel(3, 1);
        }

        if ((clk114 || (skctl_ & SK_PADDLE)) && pot_counter_ < 228) {
            ++pot_counter_;
            for (int i=0; i<8; ++i) {
                if (pot_[static_cast<std::size_t>(i)] < pot_counter_ || pot_counter_ == 228)
                    allpot_ |= static_cast<u8>(1u << i);
            }
        }
    }

    // The propagation-delay/borrow order is significant for joined 16-bit
    // channels and follows the silicon-level timer behavior.  The DAC sum can
    // only change at one of these borrow events (or on a register write), so
    // avoid re-summing eight channel/filter predicates on every POKEY clock.
    bool levelChanged = false;
    if (channels_[2].checkBorrow()) {
        levelChanged = true;
        if (audctl_ & CH34_JOINED) incrementChannel(3, 1);
        else channels_[2].resetCounter();
        processChannel(2);
        if (audctl_ & CH1_FILTER) channels_[0].filter_sample = channels_[0].output;
        else channels_[0].filter_sample = true;
    }

    if (channels_[3].checkBorrow()) {
        levelChanged = true;
        if (audctl_ & CH34_JOINED) channels_[2].resetCounter();
        channels_[3].resetCounter();
        processChannel(3);
        if (audctl_ & CH2_FILTER) channels_[1].filter_sample = channels_[1].output;
        else channels_[1].filter_sample = true;
    }

    if ((skctl_ & SK_TWOTONE) && channels_[1].borrow == 1) {
        channels_[0].resetCounter();
        levelChanged = true;
    }

    if (channels_[0].checkBorrow()) {
        levelChanged = true;
        if (audctl_ & CH12_JOINED) {
            incrementChannel(1, 1);
        } else {
            channels_[0].resetCounter();
            // Two-tone mode can reset channel 2 from channel 1 according to
            // the serial-output state. Atari Tetris does not use serial I/O,
            // but honoring the idle SEROC/BREAK case completes the timer path.
            const bool serialOutHigh = (irqst_ & IRQ_SEROC) ? !(skctl_ & SK_BREAK) : ((serout_ & 1u) != 0);
            if ((skctl_ & SK_TWOTONE) && serialOutHigh) channels_[1].resetCounter();
        }
        processChannel(0);
    }

    if (channels_[1].checkBorrow()) {
        levelChanged = true;
        if (audctl_ & CH12_JOINED) channels_[0].resetCounter();
        channels_[1].resetCounter();
        processChannel(1);
    }

    if (levelChanged) recomputeLevel();
}

void PokeyChip::write(u8 reg, u8 value) {
    reg &= 0x0f;
    switch (reg) {
        case 0x00: channels_[0].audf = value; break;
        case 0x01: channels_[0].audc = value; break;
        case 0x02: channels_[1].audf = value; break;
        case 0x03: channels_[1].audc = value; break;
        case 0x04: channels_[2].audf = value; break;
        case 0x05: channels_[2].audc = value; break;
        case 0x06: channels_[3].audf = value; break;
        case 0x07: channels_[3].audc = value; break;
        case 0x08: audctl_ = value; break;
        case 0x09: // STIMER
            for (int i=0; i<4; ++i) {
                channels_[static_cast<std::size_t>(i)].resetCounter();
                channels_[static_cast<std::size_t>(i)].output = false;
                channels_[static_cast<std::size_t>(i)].filter_sample = i < 2;
            }
            break;
        case 0x0a: // SKREST: clear serial/keyboard error flags
            skstat_ &= static_cast<u8>(~(0x80u | 0x40u | 0x20u));
            break;
        case 0x0b: // POTGO
            if (skctl_ & SK_RESET) {
                allpot_ = 0;
                pot_counter_ = 0;
                pot_.fill(228);
            }
            break;
        case 0x0d: serout_ = value; break;
        case 0x0e:
            // Disabling a source acknowledges its pending status; SEROC is
            // preserved, matching the POKEY timer/serial status semantics.
            irqst_ &= static_cast<u8>(0x08u | value);
            irqen_ = value;
            break;
        case 0x0f:
            skctl_ = value;
            if (!(value & SK_RESET)) {
                irqen_ = 0;
                irqst_ &= 0x08u;
                skstat_ &= static_cast<u8>(~(0x80u | 0x40u | 0x20u));
                p4_ = p5_ = p9_ = p17_ = 0;
                clk28_ = clk114_ = 0;
            }
            break;
        default: break;
    }
    recomputeLevel();
}

u8 PokeyChip::read(u8 reg, u8 allpot) {
    reg &= 0x0f;
    if (reg <= 0x07) {
        const unsigned p = reg & 7u;
        return (allpot_ & (1u << p)) ? pot_[p] : static_cast<u8>(pot_counter_);
    }
    switch (reg) {
        case 0x08:
            if ((skctl_ & SK_RESET) == 0) return allpot_;
            allpot_ = allpot;
            return allpot_;
        case 0x09: return kbcode_;
        case 0x0a: return (audctl_ & POLY9) ? poly9Byte(p9_) : poly17Byte(p17_);
        case 0x0d: return serin_;
        case 0x0e: return static_cast<u8>(irqst_ ^ 0xffu);
        case 0x0f: return static_cast<u8>(skstat_ ^ 0xffu);
        default: return 0xff;
    }
}

int PokeyChip::linearLevel() const { return level_; }

u8 PokeyChip::regValue(int i) const {
    i &= 15;
    if (i < 8) return (i & 1) ? channels_[static_cast<std::size_t>(i >> 1)].audc
                              : channels_[static_cast<std::size_t>(i >> 1)].audf;
    if (i == 8) return audctl_;
    if (i == 14) return irqen_;
    if (i == 15) return skctl_;
    return 0;
}

TetrisAudio::TetrisAudio()
    : sample_phase_(0), samples_generated_(0), base_index_(0),
      capture_(MaxCapture), ring_start_(0), ring_size_(0) {
    reset();
}

void TetrisAudio::reset() {
    chips_[0].reset();
    chips_[1].reset();
    sample_phase_ = 0;
    samples_generated_ = 0;
    base_index_ = 0;
    ring_start_ = 0;
    ring_size_ = 0;
}

void TetrisAudio::append(s16 value) {
    if (ring_size_ < MaxCapture) {
        const std::size_t pos = (ring_start_ + ring_size_) % MaxCapture;
        capture_[pos] = value;
        ++ring_size_;
    } else {
        capture_[ring_start_] = value;
        ring_start_ = (ring_start_ + 1) % MaxCapture;
        ++base_index_;
    }
    ++samples_generated_;
}

void TetrisAudio::tick(int cpuCycles) {
    // One 6502 cycle is one POKEY input clock on Atari Tetris.
    // Generate 192 kHz output from the exact 8/master-clock rational ratio.
    for (int cycle=0; cycle<cpuCycles; ++cycle) {
        chips_[0].clock();
        chips_[1].clock();
        sample_phase_ += 8ull * static_cast<u64>(HostSampleRate);
        while (sample_phase_ >= static_cast<u64>(TetrisTiming::MasterClockHz)) {
            sample_phase_ -= static_cast<u64>(TetrisTiming::MasterClockHz);

            // MAME's legacy POKEY DAC gain is 32767/11/4 per active volume
            // step and Atari Tetris routes each of its two chips at 0.50.
            // Clip each chip before applying the board route, then fold to mono.
            static const int PokeyGain = 32767 / 11 / 4;
            const int p0 = std::min(32767, chips_[0].linearLevel() * PokeyGain);
            const int p1 = std::min(32767, chips_[1].linearLevel() * PokeyGain);
            append(static_cast<s16>((p0 + p1) / 2));
        }
    }
}

void TetrisAudio::copySamplesSince(u64 absoluteIndex, std::vector<s16>& out, u64& nextIndex) const {
    if (absoluteIndex < base_index_) absoluteIndex = base_index_;
    if (absoluteIndex > samples_generated_) absoluteIndex = samples_generated_;

    const u64 available64 = samples_generated_ - absoluteIndex;
    const std::size_t available = static_cast<std::size_t>(std::min<u64>(available64, ring_size_));
    const std::size_t logicalOffset = static_cast<std::size_t>(absoluteIndex - base_index_);
    const std::size_t firstPos = (ring_start_ + logicalOffset) % MaxCapture;

    out.clear();
    out.reserve(available);
    if (available != 0) {
        const std::size_t firstCount = std::min(available, MaxCapture - firstPos);
        out.insert(out.end(), capture_.begin() + static_cast<std::ptrdiff_t>(firstPos),
                   capture_.begin() + static_cast<std::ptrdiff_t>(firstPos + firstCount));
        if (firstCount < available) {
            out.insert(out.end(), capture_.begin(),
                       capture_.begin() + static_cast<std::ptrdiff_t>(available - firstCount));
        }
    }
    nextIndex = samples_generated_;
}

} // namespace board_tetris
