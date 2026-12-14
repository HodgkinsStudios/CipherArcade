#include "AlsaAudioBackend.h"
#include <dlfcn.h>
#include <cerrno>
#include <algorithm>
#include <unistd.h>

namespace cipherarcade_frontend {
namespace {
// Values from ALSA's stable public enums. Keeping them local avoids requiring
// development headers while libasound itself is resolved dynamically.
const int kPlayback = 0;            // SND_PCM_STREAM_PLAYBACK
const int kNonBlock = 0x00000001;   // SND_PCM_NONBLOCK
const int kFormatS16LE = 2;         // SND_PCM_FORMAT_S16_LE
const int kAccessRwInterleaved = 3; // SND_PCM_ACCESS_RW_INTERLEAVED
const unsigned int kHostRate = 48000;
const unsigned int kLatencyUs = 60000;
}

AlsaAudioBackend::AlsaAudioBackend()
    : library_(0), pcm_(0), pcm_open_(0), pcm_set_params_(0), pcm_writei_(0),
      pcm_recover_(0), pcm_prepare_(0), pcm_drop_(0), pcm_close_(0), strerror_(0),
      resample_sum_(0), resample_count_(0), submitted_source_samples_(0),
      submitted_host_frames_(0), dropped_host_frames_(0) {}

AlsaAudioBackend::~AlsaAudioBackend() { shutdown(); }

bool AlsaAudioBackend::initialize(std::string& error) {
    shutdown();
    // Avoid asking ALSA to enumerate a nonexistent device in headless/CI
    // environments; libasound otherwise prints its own diagnostics to stderr.
    if (access("/dev/snd", F_OK) != 0) {
        error = "No /dev/snd device is present; host audio is disabled";
        return false;
    }
    library_ = dlopen("libasound.so.2", RTLD_NOW | RTLD_LOCAL);
    if (!library_) {
        error = "libasound.so.2 is not available; host audio is disabled";
        return false;
    }

#define LOAD_ALSA(member, name) \
    do { member = reinterpret_cast<decltype(member)>(dlsym(library_, name)); \
         if (!member) { error = std::string("ALSA symbol missing: ") + name; shutdown(); return false; } } while (0)
    LOAD_ALSA(pcm_open_, "snd_pcm_open");
    LOAD_ALSA(pcm_set_params_, "snd_pcm_set_params");
    LOAD_ALSA(pcm_writei_, "snd_pcm_writei");
    LOAD_ALSA(pcm_recover_, "snd_pcm_recover");
    LOAD_ALSA(pcm_prepare_, "snd_pcm_prepare");
    LOAD_ALSA(pcm_drop_, "snd_pcm_drop");
    LOAD_ALSA(pcm_close_, "snd_pcm_close");
    LOAD_ALSA(strerror_, "snd_strerror");
#undef LOAD_ALSA

    int rc = pcm_open_(&pcm_, "default", kPlayback, kNonBlock);
    if (rc < 0 || !pcm_) {
        error = std::string("ALSA default playback device unavailable") +
                (strerror_ ? std::string(": ") + strerror_(rc) : std::string());
        pcm_ = 0;
        shutdown();
        return false;
    }

    rc = pcm_set_params_(pcm_, kFormatS16LE, kAccessRwInterleaved, 2,
                         kHostRate, 0, kLatencyUs);
    if (rc < 0) {
        error = std::string("ALSA could not configure 48 kHz stereo S16 playback") +
                (strerror_ ? std::string(": ") + strerror_(rc) : std::string());
        shutdown();
        return false;
    }

    resample_sum_ = 0; resample_right_=0;
    resample_count_ = 0;
    submitted_source_samples_ = 0;
    submitted_host_frames_ = 0;
    dropped_host_frames_ = 0;
    return true;
}

void AlsaAudioBackend::shutdown() {
    if (pcm_ && pcm_close_) pcm_close_(pcm_);
    pcm_ = 0;
    pcm_open_ = 0;
    pcm_set_params_ = 0;
    pcm_writei_ = 0;
    pcm_recover_ = 0;
    pcm_prepare_ = 0;
    pcm_drop_ = 0;
    pcm_close_ = 0;
    strerror_ = 0;
    if (library_) dlclose(library_);
    library_ = 0;
    resample_sum_ = 0; resample_right_=0;
    resample_count_ = 0;
}

void AlsaAudioBackend::flush() {
    resample_sum_ = 0; resample_right_=0;
    resample_count_ = 0;
    host_buffer_.clear();
    if (!pcm_) return;
    if (pcm_drop_) pcm_drop_(pcm_);
    if (pcm_prepare_) pcm_prepare_(pcm_);
}

void AlsaAudioBackend::submit(const std::vector<std::int16_t>& samples,int rate,int channels) {
    if (samples.empty()||rate<=0||rate>1000000||(channels!=1&&channels!=2)) return;
    submitted_source_samples_ += samples.size();
    if(resample_rate_!=rate){resample_sum_=resample_right_=resample_count_=0;resample_rate_=rate;}
    host_buffer_.clear();
    host_buffer_.reserve((samples.size()/channels*48000ULL/rate+2)*2);
    for(std::size_t i=0;i+channels<=samples.size();i+=channels){
        int remaining=48000;
        while(remaining){int n=std::min(remaining,rate-resample_count_);remaining-=n;
            resample_sum_+=int64_t(samples[i])*n;resample_right_+=int64_t(samples[i+channels-1])*n;resample_count_+=n;
            if(resample_count_==rate){auto round=[rate](int64_t v){return static_cast<std::int16_t>(std::clamp((v>=0?v+rate/2:v-rate/2)/rate,int64_t(-32768),int64_t(32767)));};
                host_buffer_.push_back(round(resample_sum_));host_buffer_.push_back(round(resample_right_));resample_sum_=resample_right_=resample_count_=0;}
        }
    }

    if (!pcm_ || host_buffer_.empty()) return;

    std::size_t offset = 0;
    while (offset < host_buffer_.size()/2) {
        const unsigned long remaining = static_cast<unsigned long>(host_buffer_.size()/2 - offset);
        long written = pcm_writei_(pcm_, &host_buffer_[offset*2], remaining);
        if (written > 0) {
            offset += static_cast<std::size_t>(written);
            submitted_host_frames_ += static_cast<std::uint64_t>(written);
            continue;
        }

        if (written == -EAGAIN || written == 0) {
            dropped_host_frames_ += static_cast<std::uint64_t>(host_buffer_.size()/2 - offset);
            break;
        }

        const int recovered = pcm_recover_ ? pcm_recover_(pcm_, static_cast<int>(written), 1) : -1;
        if (recovered < 0) {
            if (pcm_prepare_) pcm_prepare_(pcm_);
            dropped_host_frames_ += static_cast<std::uint64_t>(host_buffer_.size()/2 - offset);
            break;
        }
    }
}

} // namespace cipherarcade_frontend
