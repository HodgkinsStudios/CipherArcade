#include "BubbleAudio.h"
#include "../core/Timing.h"
#include <algorithm>
#include <cmath>

namespace board_bubblebobble {
namespace {
static const int kClock=3000000;
static const int kHostRate=BubbleTiming::AudioSampleRateHz;
static const int kSsgAmp[32]={
     0,   32,   78,  141,  178,  222,  262,  306,
   369,  441,  509,  585,  701,  836,  965, 1112,
  1334, 1595, 1853, 2146, 2576, 3081, 3576, 4135,
  5000, 6006, 7023, 8155, 9963,11976,14132,16382};
}

BubbleAudio::BubbleAudio():irq_cpu_(0),opn_fm_(ymfocus::YamahaFmCore::OPN_YM2203),opl_fm_(ymfocus::YamahaFmCore::OPL_YM3526){reset();}

void BubbleAudio::chipReset(){
    // /SRESET resets the Yamaha chips and their timer/status state, but the
    // physical 3 MHz clock and the speaker/output timeline keep running.
    ym2203_addr_=ym3526_addr_=ym2203_status_=ym3526_status_=0;
    opn_.fill(0);opl_.fill(0);
    opn_freq_high_latch_.fill(0);opn_multi_high_latch_.fill(0);
    opn_prescale_=6;opn_busy_cycles_=0;
    opn_timer_a_cycles_=opn_timer_b_cycles_=opl_timer1_cycles_=opl_timer2_cycles_=0;
    opn_timer_a_period_=opn_timer_b_period_=opl_timer1_period_=opl_timer2_period_=0;
    opn_ta_run_=opn_tb_run_=opn_ta_irq_=opn_tb_irq_=false;
    opl_t1_run_=opl_t2_run_=opl_t1_mask_=opl_t2_mask_=false;
    irq_active_=false;
    if(irq_cpu_) irq_cpu_->clearIrq();

    opn_fm_.reset();opl_fm_.reset();
    opn_fm_prev_=opn_fm_sample_=opl_fm_prev_=opl_fm_sample_=0;
    ssg_tone_count_.fill(0);ssg_tone_state_.fill(0);
    ssg_noise_count_=0;ssg_noise_lfsr_=1;ssg_env_count_=0;ssg_env_state_=0;
    ssg_last_.fill(0);
    // Deliberately preserve native/raw-clock accumulators, partial SSG mix,
    // host sample phase, the analog DC-blocker state, and queued samples.
}

void BubbleAudio::reset(){
    enabled_=true;
    opn_fm_accum_=opl_fm_accum_=ssg_accum_=sample_clock_accum_=0;
    opn_fm_ticks_=opl_fm_ticks_=0;
    ssg_accum_out_.fill(0);ssg_accum_count_=0;
    hp_x_prev_=hp_y_prev_=0.0;
    samples_generated_=captured_base_=clipped_samples_=0;
    samples_.clear();samples_.reserve(kHostRate*2);
    chipReset();
}

void BubbleAudio::ym2203Address(u8 v){
    ym2203_addr_=v;
    // YM2203 prescaler selection is performed by ADDRESS writes, not data writes.
    if(v==0x2d){opn_prescale_=6;opn_fm_.setPrescale(6);}
    else if(v==0x2e && opn_prescale_==6){opn_prescale_=3;opn_fm_.setPrescale(3);}
    else if(v==0x2f){opn_prescale_=2;opn_fm_.setPrescale(2);}
}

u8 BubbleAudio::ym2203Status() const{return u8(ym2203_status_|(opn_busy_cycles_>0?0x80u:0u));}
u8 BubbleAudio::ym2203DataRead() const{return ym2203_addr_<0x10?opn_[ym2203_addr_]:0;}
u8 BubbleAudio::ym3526Status() const{
    const u8 masked=u8((opl_t1_mask_?0x40u:0u)|(opl_t2_mask_?0x20u:0u));
    return u8((ym3526_status_&u8(~masked))|0x06u);
}

void BubbleAudio::ym2203Data(u8 v){
    const u8 r=ym2203_addr_,old=opn_[r];
    opn_fm_.write(r,v);
    if(r>=0xa4&&r<=0xa6){opn_freq_high_latch_[r-0xa4]=u8(v&0x3f);}
    else if(r>=0xac&&r<=0xae){opn_multi_high_latch_[r-0xac]=u8(v&0x3f);}
    else{
        opn_[r]=v;
        if(r>=0xa0&&r<=0xa2)opn_[r+4]=opn_freq_high_latch_[r-0xa0];
        if(r>=0xa8&&r<=0xaa)opn_[r+4]=opn_multi_high_latch_[r-0xa8];
    }
    opn_busy_cycles_=int(32*opn_prescale_);
    if(r==0x27){
        if(v&0x10) ym2203_status_&=~1u;
        if(v&0x20) ym2203_status_&=~2u;
        const bool newTa=(v&1)!=0,newTb=(v&2)!=0;
        opn_ta_irq_=(v&4)!=0;
        opn_tb_irq_=(v&8)!=0;
        if(newTa && !(old&1)){
            const unsigned ta=(unsigned(opn_[0x24])<<2)|(opn_[0x25]&3u);
            opn_timer_a_period_=u64(1024u-ta)*12u*opn_prescale_;
            opn_timer_a_cycles_=0;
        }else if(!newTa){opn_timer_a_period_=opn_timer_a_cycles_=0;}
        if(newTb && !(old&2)){
            const u64 full=u64(16u*(256u-opn_[0x26]))*12u*opn_prescale_;
            const u64 phase=(opn_fm_ticks_&15u)*12u*opn_prescale_;
            opn_timer_b_period_=full>phase?full-phase:full;
            opn_timer_b_cycles_=0;
        }else if(!newTb){opn_timer_b_period_=opn_timer_b_cycles_=0;}
        opn_ta_run_=newTa;
        opn_tb_run_=newTb;
        updateIrq();
    }else if(r==0x0d){ssg_env_state_=0;ssg_env_count_=0;}
}

void BubbleAudio::ym3526Data(u8 v){
    const u8 r=ym3526_addr_,old=opl_[r];opl_[r]=v;opl_fm_.write(r,v);
    if(r==0x04){
        if(v&0x80){
            // OPL RST clears timer/IRQ status while preserving the mode bits.
            ym3526_status_&=~0xe0u;
            opl_[r]=u8(old|0x80u);
        }else{
            // OPL mask bits also clear the corresponding already-pending flag
            // on the mode-register write; later overflows can become hidden
            // pending flags and are exposed if subsequently unmasked.
            if(v&0x40) ym3526_status_&=~0x40u;
            if(v&0x20) ym3526_status_&=~0x20u;
            const bool newT1=(v&1)!=0,newT2=(v&2)!=0;
            if(newT1 && !(old&1)){
                opl_timer1_period_=u64(256u-opl_[0x02])*288u;
                opl_timer1_cycles_=0;
            }else if(!newT1){opl_timer1_period_=opl_timer1_cycles_=0;}
            if(newT2 && !(old&2)){
                const u64 full=u64(256u-opl_[0x03])*1152u;
                const u64 phase=(opl_fm_ticks_&15u)*72u;
                opl_timer2_period_=full>phase?full-phase:full;
                opl_timer2_cycles_=0;
            }else if(!newT2){opl_timer2_period_=opl_timer2_cycles_=0;}
            opl_t1_run_=newT1;
            opl_t2_run_=newT2;
            opl_t2_mask_=(v&0x20)!=0;
            opl_t1_mask_=(v&0x40)!=0;
        }
        updateIrq();
    }
}

void BubbleAudio::updateIrq(){
    const bool opn=((ym2203_status_&1)&&opn_ta_irq_)||((ym2203_status_&2)&&opn_tb_irq_);
    const bool opl=((ym3526_status_&0x40)&&!opl_t1_mask_)||((ym3526_status_&0x20)&&!opl_t2_mask_);
    if(opl)ym3526_status_|=0x80;else ym3526_status_&=~0x80u;irq_active_=opn||opl;
    if(irq_cpu_){if(irq_active_)irq_cpu_->requestIrq(0xff);else irq_cpu_->clearIrq();}
}

void BubbleAudio::tickTimers(int cycles){
    if(opn_busy_cycles_>0) opn_busy_cycles_=std::max(0,opn_busy_cycles_-cycles);

    if(opn_ta_run_ && opn_timer_a_period_){
        opn_timer_a_cycles_+=u64(cycles);
        while(opn_timer_a_cycles_>=opn_timer_a_period_){
            opn_timer_a_cycles_-=opn_timer_a_period_;
            ym2203_status_|=1u;
            opn_fm_.timerAOverflow();
            const unsigned ta=(unsigned(opn_[0x24])<<2)|(opn_[0x25]&3u);
            opn_timer_a_period_=u64(1024u-ta)*12u*opn_prescale_;
        }
    }
    if(opn_tb_run_ && opn_timer_b_period_){
        opn_timer_b_cycles_+=u64(cycles);
        while(opn_timer_b_cycles_>=opn_timer_b_period_){
            opn_timer_b_cycles_-=opn_timer_b_period_;
            ym2203_status_|=2u;
            // The /16 Timer-B prescaler phase correction applies only when
            // the timer is initially loaded; automatic reloads use full periods.
            opn_timer_b_period_=u64(16u*(256u-opn_[0x26]))*12u*opn_prescale_;
        }
    }
    if(opl_t1_run_ && opl_timer1_period_){
        opl_timer1_cycles_+=u64(cycles);
        while(opl_timer1_cycles_>=opl_timer1_period_){
            opl_timer1_cycles_-=opl_timer1_period_;
            ym3526_status_|=0x40u;
            opl_fm_.timerAOverflow();
            opl_timer1_period_=u64(256u-opl_[0x02])*288u;
        }
    }
    if(opl_t2_run_ && opl_timer2_period_){
        opl_timer2_cycles_+=u64(cycles);
        while(opl_timer2_cycles_>=opl_timer2_period_){
            opl_timer2_cycles_-=opl_timer2_period_;
            ym3526_status_|=0x20u;
            opl_timer2_period_=u64(256u-opl_[0x03])*1152u;
        }
    }
    updateIrq();
}

void BubbleAudio::clockSsg(){
    for(unsigned ch=0;ch<3;ch++){
        ++ssg_tone_count_[ch];unsigned p=unsigned(opn_[ch*2])|((unsigned(opn_[ch*2+1])&15u)<<8);
        if(p==0) p=1;
        if(ssg_tone_count_[ch]>=p){ssg_tone_state_[ch]^=1;ssg_tone_count_[ch]=0;}
    }
    ++ssg_noise_count_;unsigned np=opn_[6]&31u;if(np==0)np=1;
    if((ssg_noise_count_>>1)>=np && ssg_noise_count_!=1){ssg_noise_lfsr_^=((ssg_noise_lfsr_&1u)^((ssg_noise_lfsr_>>3)&1u))<<17;ssg_noise_lfsr_>>=1;ssg_noise_count_=0;}
    ++ssg_env_count_;unsigned ep=unsigned(opn_[11])|(unsigned(opn_[12])<<8);if(ep==0)ep=1;if(ssg_env_count_>=ep){++ssg_env_state_;ssg_env_count_=0;}
    updateSsgOutput();for(unsigned ch=0;ch<3;ch++)ssg_accum_out_[ch]+=ssg_last_[ch];++ssg_accum_count_;
}

void BubbleAudio::updateSsgOutput(){
    const u8 shape=opn_[0x0d];unsigned hold=shape&1,alt=(shape>>1)&1,atk=(shape>>2)&1,cont=(shape>>3)&1,env;
    if((hold||(cont^1u))&&ssg_env_state_>=32){ssg_env_state_=32;env=((atk^alt)&cont)?31u:0u;}
    else{unsigned a=atk;if(alt)a^=(ssg_env_state_>>5)&1;env=(ssg_env_state_&31)^(a?0u:31u);}
    const u8 mix=opn_[7];for(unsigned ch=0;ch<3;ch++){
        unsigned noiseOn=((mix>>(ch+3))&1u)|(ssg_noise_lfsr_&1u);unsigned toneOn=((mix>>ch)&1u)|ssg_tone_state_[ch];unsigned lev=0;
        if(noiseOn&toneOn){u8 vr=opn_[8+ch];if(vr&0x10)lev=env;else{unsigned f=vr&15;lev=f?(f*2+1):0;}}
        ssg_last_[ch]=kSsgAmp[lev];
    }
}

s16 BubbleAudio::mixHostSample(){
    if(!enabled_)return 0;
    int32_t ssg[3];for(unsigned ch=0;ch<3;ch++)ssg[ch]=ssg_accum_count_?int32_t(ssg_accum_out_[ch]/ssg_accum_count_):ssg_last_[ch];
    ssg_accum_out_.fill(0);ssg_accum_count_=0;
    // Reconstruct each ~41.667 kHz FM stream at the 48 kHz host rate with
    // one-source-sample-delayed linear interpolation instead of a zero-order
    // hold. The fixed delay is inaudible (~24 us) and suppresses upsampling
    // images without changing chip-side phase/envelope/timer behavior.
    const double opnDiv=12.0*double(opn_prescale_);
    const double opnFrac=opnDiv>0.0?double(opn_fm_accum_)/opnDiv:0.0;
    const double oplFrac=double(opl_fm_accum_)/72.0;
    const double opnFm=double(opn_fm_prev_)+(double(opn_fm_sample_)-opn_fm_prev_)*opnFrac;
    const double oplFm=double(opl_fm_prev_)+(double(opl_fm_sample_)-opl_fm_prev_)*oplFrac;
    // MAME's board routing: all four YM2203 outputs @ 0.25, YM3526 @ 0.50.
    double x=0.25*(opnFm+ssg[0]+ssg[1]+ssg[2])+0.50*oplFm;
    // Approximate output AC coupling at ~10 Hz; removes PSG DC without touching music bass.
    const double r=0.998692;double y=x-hp_x_prev_+r*hp_y_prev_;hp_x_prev_=x;hp_y_prev_=y;
    long v=std::lround(y);if(v>32767){v=32767;++clipped_samples_;}else if(v<-32768){v=-32768;++clipped_samples_;}return s16(v);
}

void BubbleAudio::tickSoundCycles(int cycles){
    if(cycles<=0) return;
    tickTimers(cycles);
    opn_fm_accum_+=cycles;const u64 opnDiv=12u*opn_prescale_;while(opn_fm_accum_>=opnDiv){opn_fm_accum_-=opnDiv;opn_fm_prev_=opn_fm_sample_;opn_fm_sample_=opn_fm_.clock();++opn_fm_ticks_;}
    opl_fm_accum_+=cycles;while(opl_fm_accum_>=72u){opl_fm_accum_-=72u;opl_fm_prev_=opl_fm_sample_;opl_fm_sample_=opl_fm_.clock();++opl_fm_ticks_;}
    ssg_accum_+=cycles;const u64 ssgDiv=(opn_prescale_==6)?16u:((opn_prescale_==3)?8u:4u);while(ssg_accum_>=ssgDiv){ssg_accum_-=ssgDiv;clockSsg();}
    sample_clock_accum_+=u64(cycles)*kHostRate;while(sample_clock_accum_>=u64(kClock)){sample_clock_accum_-=kClock;samples_.push_back(mixHostSample());++samples_generated_;}
    const std::size_t oneSecond=kHostRate;if(samples_.size()>oneSecond*2){samples_.erase(samples_.begin(),samples_.begin()+oneSecond);captured_base_+=oneSecond;}
}

void BubbleAudio::clearSamples(){captured_base_+=samples_.size();samples_.clear();}
void BubbleAudio::copySamplesSince(u64 a,std::vector<s16>& out,u64& next) const{if(a<captured_base_)a=captured_base_;u64 end=captured_base_+samples_.size();if(a>end)a=end;std::size_t i=std::size_t(a-captured_base_);out.assign(samples_.begin()+i,samples_.end());next=end;}
}
