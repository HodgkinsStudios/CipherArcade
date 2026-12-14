#include "SpectarAudio.h"
#include <algorithm>
#include <cmath>

namespace board_spectar {
namespace {

// MAME's Exidy/Spectar driver routes the SAMPLES device (shot, crash,
// Spectar slow/fast and the raw programmable tone) at 0.25.  Exidy's own
// Spectar technical manual additionally states that Spectar does not use the
// separate CPU MUSIC signal.  The dedicated Spectar mixer therefore starts
// from silence and applies the 0.25 route to sample-device content.
const double kReferenceSamplesRoute = 0.25;
const double kSampleDeviceFullScale = 32768.0 * kReferenceSamplesRoute;

// Exact 32-sample raw tone waveform used by MAME for the Targ/Spectar
// programmable tone generator.  The original samples_device treats these as
// signed 16-bit PCM, so the reference 0.25 route is applied after normalizing
// the waveform rather than adding these values at full amplitude.
const int16_t kToneWave[32] = {
    0x0f0f,0x0f0f,0x0f0f,0x0606,0x0606,0x0909,0x0909,0x0606,
    0x0606,0x0909,0x0606,0x0d0d,0x0f0f,0x0f0f,0x0d0d,0x0000,
    -0x191a,-0x2122,-0x1e1f,-0x191a,-0x1314,-0x191a,-0x1819,-0x1819,
    -0x1819,-0x1314,-0x1314,-0x1314,-0x1819,-0x1e1f,-0x1e1f,-0x1819
};

inline int clamp16(int v) { return std::max(-32768, std::min(32767, v)); }
inline double clampUnit(double v) { return std::max(-1.0, std::min(1.0, v)); }
inline int routeSampleDevice(double normalized) {
    return static_cast<int>(std::lround(clampUnit(normalized) * kSampleDeviceFullScale));
}

} // namespace

SpectarAudio::SpectarAudio() : ring_(SampleRate * 3) { reset(); }

void SpectarAudio::reset() {
    std::fill(ring_.begin(), ring_.end(), 0);
    total_samples_=0; sample_accum_=0; ring_write_=0; port1_last_=0; tone_freq_=0;
    tone_active_=false; tone_audible_=false; tone_phase_=0.0; tone_playback_rate_=525000.0;
    shot_left_=0; crash_left_=0; crash_long_=false;
    spectar_loop_on_=false; spectar_loop_slow_=true; spectar_phase_=0.0;
    lfsr_=0x1ffffu;
}

void SpectarAudio::advanceCycles(int cycles) {
    if (cycles <= 0) return;
    // samples/cycle = 192000 / (11289000/16) = 3072000/11289000.
    sample_accum_ += static_cast<u64>(cycles) * 3072000ULL;
    while (sample_accum_ >= 11289000ULL) {
        sample_accum_ -= 11289000ULL;
        ring_[ring_write_] = renderSample();
        if (++ring_write_ == ring_.size()) ring_write_ = 0;
        ++total_samples_;
    }
}

int SpectarAudio::noiseSample() {
    const u32 bit = ((lfsr_ >> 0) ^ (lfsr_ >> 3)) & 1u;
    lfsr_ = (lfsr_ >> 1) | (bit << 16);
    return (lfsr_ & 1u) ? 1 : -1;
}

void SpectarAudio::triggerShot() { shot_left_ = SampleRate * 11 / 100; }
void SpectarAudio::triggerCrash(bool longExplosion) {
    crash_long_ = longExplosion;
    crash_left_ = SampleRate * (longExplosion ? 55 : 28) / 100;
}

void SpectarAudio::control1(u8 data) {
    // Bit 0 is CPU MUSIC on the shared Targ/Spectar control latch, but
    // Exidy's Spectar technical manual explicitly states that SPECTAR does
    // not use this signal.  It is intentionally ignored in this dedicated
    // Spectar backend; the audible music is produced by the TONE generator.

    // Bit 1: shot.  Hardware/software behavior retriggers on a rising edge and
    // permits a falling-edge start only when the previous shot has finished.
    const bool fallShot = !(data & 0x02) && (port1_last_ & 0x02);
    const bool riseShot =  (data & 0x02) && !(port1_last_ & 0x02);
    if (fallShot && shot_left_ <= 0) triggerShot();
    if (riseShot) triggerShot();

    // Bit 5 rising edge: crash/explosion.  Bit 6 selects the long/short path
    // exactly as Spectar's current MAME driver does.
    if ((data & 0x20) && !(port1_last_ & 0x20)) triggerCrash((data & 0x40) != 0);

    // Bits 4/3: continuous Spectar sound.  Bit 4 stops channel 2; when it is
    // clear, a bit-3 transition starts the slow (1) or fast (0) loop.
    if (data & 0x10) {
        spectar_loop_on_ = false;
    } else if ((data ^ port1_last_) & 0x08) {
        spectar_loop_on_ = true;
        spectar_loop_slow_ = (data & 0x08) != 0;
        spectar_phase_ = 0.0;
    }

    // Bit 7: programmable game-tone enable.  A rising edge only arms the tone;
    // the reference driver does not make it audible until a $5201 frequency
    // write calls adjust_sample().
    if (!(data & 0x80) && (port1_last_ & 0x80)) {
        tone_active_ = false;
        tone_audible_ = false;
    }
    if ((data & 0x80) && !(port1_last_ & 0x80)) tone_active_ = true;

    port1_last_ = data;
}

void SpectarAudio::control2(u8 data) {
    tone_freq_ = data;
    // MAME's samples_device keeps the previous playback rate for the two mute
    // preload values and changes only the channel volume.  Preserve that
    // phase-continuity detail instead of freezing/restarting the oscillator.
    if (tone_freq_ != 0x00 && tone_freq_ != 0xff)
        tone_playback_rate_ = 525000.0 / static_cast<double>(0xff - tone_freq_);
    tone_audible_ = tone_active_ && tone_freq_ != 0x00 && tone_freq_ != 0xff;
}

s16 SpectarAudio::renderSample() {
    // Exidy's Spectar manual explicitly says the game does not use CPU MUSIC.
    // Starting at zero also avoids feeding a permanent DC offset to the host
    // audio device while the cabinet would be acoustically silent.
    int mix = 0;

    // MAME's samples_device keeps the raw tone loop running even while its
    // output gain is zero, and linearly interpolates adjacent source samples.
    // Doing the same here preserves oscillator phase across mute/unmute and
    // removes the slightly harsher nearest-neighbour edge from older builds.
    if (tone_audible_ && tone_freq_ != 0x00 && tone_freq_ != 0xff) {
        const double posFloor = std::floor(tone_phase_);
        const int i0 = static_cast<int>(posFloor) & 31;
        const int i1 = (i0 + 1) & 31;
        const double frac = tone_phase_ - posFloor;
        const double raw = (1.0 - frac) * static_cast<double>(kToneWave[i0]) +
                           frac * static_cast<double>(kToneWave[i1]);
        mix += routeSampleDevice(raw / 32768.0);
    }
    tone_phase_ += tone_playback_rate_ / static_cast<double>(SampleRate);
    while (tone_phase_ >= 32.0) tone_phase_ -= 32.0;

    // The original shot/explosion/Spectar slow-fast channels are historical
    // external sample recordings in MAME.  The user did not supply those
    // recordings, so these remain deterministic procedural substitutes.  They
    // are now generated as normalized sample-device signals and then passed
    // through the same 0.25 reference route as the real sample channels.
    if (shot_left_ > 0) {
        const double env = static_cast<double>(shot_left_) / (SampleRate * 0.11);
        const double t = static_cast<double>(shot_left_) / SampleRate;
        const double chirp = std::sin(2.0 * 3.141592653589793 * (650.0 + 2200.0*t) * t);
        // Pre-route amplitudes chosen so the post-0.25 result matches the
        // previous release's shot balance (about 5800 tone + 1500 noise max).
        const double raw = (chirp * 23200.0 + static_cast<double>(noiseSample()) * 6000.0) / 32768.0;
        mix += static_cast<int>(std::lround(static_cast<double>(routeSampleDevice(raw)) * env));
        --shot_left_;
    }

    if (crash_left_ > 0) {
        const int full = SampleRate * (crash_long_ ? 55 : 28) / 100;
        const double env = static_cast<double>(crash_left_) / std::max(1, full);
        // Preserve the established long/short crash balance after the explicit
        // 0.25 sample-device route: ~7200 long, ~5600 short at attack.
        const double raw = static_cast<double>(noiseSample()) *
                           (crash_long_ ? 28800.0 : 22400.0) / 32768.0;
        mix += static_cast<int>(std::lround(static_cast<double>(routeSampleDevice(raw)) * env));
        --crash_left_;
    }

    if (spectar_loop_on_) {
        const double f = spectar_loop_slow_ ? 47.0 : 91.0;
        spectar_phase_ += f / SampleRate;
        if (spectar_phase_ >= 1.0) spectar_phase_ -= 1.0;
        const double sq = spectar_phase_ < 0.5 ? 1.0 : -1.0;
        // Preserve the previous slow/fast loop balance while still expressing
        // it as a normalized samples-device signal followed by the 0.25 route.
        const double raw = (sq * 8400.0 + static_cast<double>(noiseSample()) * 2600.0) / 32768.0;
        mix += routeSampleDevice(raw);
    }

    return static_cast<s16>(clamp16(mix));
}

void SpectarAudio::copySamplesSince(u64 cursor, std::vector<s16>& out, u64& nextCursor) const {
    const u64 oldest = total_samples_ > ring_.size() ? total_samples_ - ring_.size() : 0;
    const u64 begin = std::max(cursor, oldest);
    const std::size_t count = static_cast<std::size_t>(total_samples_ - begin);
    out.clear();
    out.reserve(count);
    if (count != 0) {
        // Copy the circular buffer in at most two contiguous spans.  The old
        // path performed a 64-bit modulo for every 192 kHz source sample.
        const std::size_t start = static_cast<std::size_t>(begin % ring_.size());
        const std::size_t first = std::min(count, ring_.size() - start);
        out.insert(out.end(), ring_.begin() + static_cast<std::ptrdiff_t>(start),
                   ring_.begin() + static_cast<std::ptrdiff_t>(start + first));
        if (first < count)
            out.insert(out.end(), ring_.begin(),
                       ring_.begin() + static_cast<std::ptrdiff_t>(count - first));
    }
    nextCursor = total_samples_;
}

} // namespace board_spectar
