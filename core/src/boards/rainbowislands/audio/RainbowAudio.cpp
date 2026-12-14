#include "RainbowAudio.h"
#include "../core/Timing.h"
#include "../third_party/ymfm/ymfm_opm.h"
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <limits>

namespace board_rainbowislands {

struct RainbowAudio::Impl final : public ymfm::ymfm_interface {
    explicit Impl(RainbowAudio& owner) : owner_(owner), chip_(*this) { reset(); }

    void reset(){
        clock_=0;
        next_sample_=64;
        timer_deadline_[0]=timer_deadline_[1]=-1;
        busy_end_=0;
        irq_=false;
        output_port_=0;
        chip_.reset();
    }

    void ymfm_set_timer(uint32_t tnum,int32_t clocks) override {
        assert(tnum<2);
        timer_deadline_[tnum]=(clocks<0)?-1:(int64_t(clock_)+clocks);
    }
    void ymfm_set_busy_end(uint32_t clocks) override { busy_end_=clock_+clocks; }
    bool ymfm_is_busy() override { return clock_<busy_end_; }
    void ymfm_update_irq(bool asserted) override { irq_=asserted; }
    void ymfm_external_write(ymfm::access_class type,uint32_t address,uint8_t data) override {
        if(type==ymfm::ACCESS_IO && address==0) output_port_=data&3;
    }

    void advance(uint64_t cycles){
        const uint64_t end=clock_+cycles;
        while(clock_<end){
            uint64_t event=end;
            if(next_sample_<event) event=next_sample_;
            for(int t=0;t<2;t++) if(timer_deadline_[t]>=0 && uint64_t(timer_deadline_[t])<event) event=uint64_t(timer_deadline_[t]);
            clock_=event;

            // Timers are external chip-clock events. Service them before a
            // same-clock sample edge so CSM key-ons affect that sample.
            for(int t=0;t<2;t++){
                if(timer_deadline_[t]>=0 && uint64_t(timer_deadline_[t])==clock_){
                    timer_deadline_[t]=-1;
                    m_engine->engine_timer_expired(uint32_t(t));
                }
            }
            if(next_sample_==clock_){
                owner_.emitSample();
                next_sample_+=64;
            }
            if(event==end) break;
        }
    }

    RainbowAudio& owner_;
    ymfm::ym2151 chip_;
    uint64_t clock_=0;
    uint64_t next_sample_=64;
    int64_t timer_deadline_[2]{-1,-1};
    uint64_t busy_end_=0;
    bool irq_=false;
    uint8_t output_port_=0;
};

RainbowAudio::RainbowAudio() : impl_(new Impl(*this)) { reset(); }
RainbowAudio::~RainbowAudio() = default;

void RainbowAudio::reset(){
    enabled_=true;
    address_=0;
    generated_=base_=0;
    register_writes_=keyon_writes_=keyon_events_=0;
    std::fill(std::begin(key_masks_),std::end(key_masks_),u8(0));
    ring_.clear();
    ring_.reserve((std::size_t)RainbowTiming::AudioSampleRateHz*4);
    impl_->reset();
}

void RainbowAudio::writeAddress(u8 a){ address_=a; impl_->chip_.write_address(a); }

void RainbowAudio::writeData(u8 v){
    ++register_writes_;
    if(address_==0x08){
        ++keyon_writes_;
        const int ch=v&7;
        const u8 mask=(v>>3)&0x0f;
        const u8 rising=mask & u8(~key_masks_[ch]);
        for(int i=0;i<4;i++) if(rising&(1u<<i)) ++keyon_events_;
        key_masks_[ch]=mask;
    }
    impl_->chip_.write_data(v);
}

u8 RainbowAudio::readStatus() const { return const_cast<Impl*>(impl_.get())->chip_.read_status(); }
u8 RainbowAudio::outputPort() const { return impl_->output_port_; }
bool RainbowAudio::irq() const { return impl_->irq_; }

void RainbowAudio::emitSample(){
    ymfm::ym2151::output_data output;
    impl_->chip_.generate(&output,1);
    // Reference MAME board routing: output 0 -> mono 0.50, output 1 -> mono 0.50.
    int32_t mono=(output.data[0]+output.data[1])/2;
    mono=std::max<int32_t>(-32768,std::min<int32_t>(32767,mono));
    if(!enabled_) mono=0;
    const std::size_t cap=(std::size_t)RainbowTiming::AudioSampleRateHz*3;
    if(ring_.size()>cap+32768){ring_.erase(ring_.begin(),ring_.begin()+32768);base_+=32768;}
    ring_.push_back((s16)mono);
    ++generated_;
}

void RainbowAudio::tickSoundCycles(int cycles){ if(cycles>0) impl_->advance(uint64_t(cycles)); }

void RainbowAudio::copySamplesSince(u64 idx,std::vector<s16>&out,u64&next) const {
    if(idx<base_) idx=base_;
    u64 off=idx-base_;
    if(off>ring_.size()) off=ring_.size();
    out.assign(ring_.begin()+(std::ptrdiff_t)off,ring_.end());
    next=base_+ring_.size();
}

} // namespace board_rainbowislands
