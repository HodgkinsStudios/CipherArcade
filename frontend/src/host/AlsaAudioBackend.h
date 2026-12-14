#pragma once

#include <string>
#include <cstdint>
#include <vector>

namespace cipherarcade_frontend {

// Optional Ubuntu host playback. This class is deliberately outside the
// emulated machine: PacmanAudio remains the deterministic 192 kHz source of
// truth and this backend only consumes/resamples a copy for the user's speaker.
// ALSA is loaded at runtime so Code::Blocks builds need no ALSA headers or
// link-time libasound dependency.
class AlsaAudioBackend {
public:
    AlsaAudioBackend();
    ~AlsaAudioBackend();

    bool initialize(std::string& error);
    void shutdown();
    bool available() const { return pcm_ != 0; }

    // Input is signed mono 192 kHz PCM. Pac-Man's internal stream is exactly
    // four times 48 kHz, so the host conversion is a deterministic 4:1 box
    // filter with no fractional clock or feedback into emulation.
    void submit192k(const std::vector<std::int16_t>& samples) {submit(samples,192000);}
    void submit(const std::vector<std::int16_t>& samples,int rate,int channels=1);
    // Discard queued host audio and reset the 4:1 resampler. Used when the
    // timeline changes direction (rewind/load) so stale forward audio cannot
    // bleed into reverse or resumed playback.
    void flush();

    std::uint64_t submittedSourceSamples() const { return submitted_source_samples_; }
    std::uint64_t submittedHostFrames() const { return submitted_host_frames_; }
    std::uint64_t droppedHostFrames() const { return dropped_host_frames_; }

private:
    typedef int (*PcmOpenFn)(void**, const char*, int, int);
    typedef int (*PcmSetParamsFn)(void*, int, int, unsigned int, unsigned int, int, unsigned int);
    typedef long (*PcmWriteiFn)(void*, const void*, unsigned long);
    typedef int (*PcmRecoverFn)(void*, int, int);
    typedef int (*PcmPrepareFn)(void*);
    typedef int (*PcmDropFn)(void*);
    typedef int (*PcmCloseFn)(void*);
    typedef const char* (*StrErrorFn)(int);

    void* library_;
    void* pcm_;
    PcmOpenFn pcm_open_;
    PcmSetParamsFn pcm_set_params_;
    PcmWriteiFn pcm_writei_;
    PcmRecoverFn pcm_recover_;
    PcmPrepareFn pcm_prepare_;
    PcmDropFn pcm_drop_;
    PcmCloseFn pcm_close_;
    StrErrorFn strerror_;

    int64_t resample_sum_, resample_right_=0;
    int resample_count_;
    int resample_rate_=0;
    std::uint64_t submitted_source_samples_;
    std::uint64_t submitted_host_frames_;
    std::uint64_t dropped_host_frames_;
    std::vector<std::int16_t> host_buffer_;
};

} // namespace cipherarcade_frontend
