#include "DonkeyKongAudio.h"
#include "../core/Timing.h"
#include "../rom/EmbeddedDonkeyKongROM.h"
#include <algorithm>
#include <cmath>
#include <limits>

namespace board_donkeykong {
namespace {
const double kPi = 3.1415926535897932384626433832795;
const double kSoundMachineCyclesPerSecond = 6000000.0 / 15.0;
const double kVp = 5.0;
const double kDt = 1.0 / static_cast<double>(DonkeyKongTiming::AudioSampleRateHz);

// DK two-board component values (ohms/farads).
const double R1=47000.0, R2=47000.0, R3=5100.0, R4=2000.0, R5=750.0;
const double R6=4700.0, R7=10000.0, R8=100000.0, R9=10000.0, R10=10000.0;
const double R14=47000.0, R15=5600.0, R16=5600.0, R17=10000.0, R18=4700.0;
const double R20=10000.0, R24=47000.0, R25=5100.0, R26=2000.0, R27=150.0;
const double R28=4700.0, R29=10000.0, R30=100000.0, R31=10000.0, R32=10000.0;
const double R35=1000.0, R36=1000.0, R38=18000.0, R39=3300000.0;
const double R44=1200.0, R45=10000.0, R46=12000.0, R47=4300.0, R48=43000.0;
const double R49=1200.0, R50=10000.0, R51=10000.0;
const double C12=1.0e-6, C13=33.0e-6, C16=1.0e-6, C17=4.7e-6;
const double C18=1.0e-6, C19=1.0e-6, C20=3.3e-6, C21=1.0e-6;
const double C23=4.7e-6, C24=10.0e-6, C25=3.3e-6, C26=3.3e-6;
const double C29=3.3e-6, C30=10.0e-6, C32=10.0e-6, C159=100.0e-9;
const double kDiode0=0.4, kDiode1=0.8;
const std::size_t kAudioRingSamples = static_cast<std::size_t>(DonkeyKongTiming::AudioSampleRateHz * 2ULL);
const u64 kFnvOffset = 1469598103934665603ULL;
const u64 kFnvPrime = 1099511628211ULL;

struct InverterTransferTable {
    std::array<double,500> value;
    InverterTransferTable() {
        const double vB=5.0, vOutLow=0.1, vOutHigh=4.9, vInFall=1.5, vInRise=3.5;
        const double b=(std::log(-std::log(vOutLow/vB))-std::log(-std::log(vOutHigh/vB))) /
                       std::log(vInRise/vInFall);
        const double a=std::exp(std::log(-std::log(vOutLow/vB))-b*std::log(vInRise/vB));
        for (std::size_t i=0;i<value.size();++i) {
            const double x=static_cast<double>(i)/(value.size()-1);
            value[i]=(x>0.0)?vB*std::exp(-a*std::pow(x,b)):vB;
        }
    }
    double sample(double x) const {
        if (x<0.0) return 5.0;
        if (x>5.0) x=5.0;
        const std::size_t idx=static_cast<std::size_t>(499.0*x/5.0);
        return value[idx];
    }
};

const InverterTransferTable& inverterTransferTable() {
    static const InverterTransferTable table;
    return table;
}

inline double safeExp(double x) {
    if (x < -745.0) return 0.0;
    if (x > 700.0) return std::exp(700.0);
    return std::exp(x);
}
}

DonkeyKongAudio::DonkeyKongAudio()
    : rom_(0), sound_cpu_(), command_latch_(0), virtual_p2_(0), dac_value_(0),
      bus_output_(0xff), irq_line_(false), sound_cycle_phase_(0), source_clock_phase_(0),
      dac_x1_(0.0), dac_x2_(0.0), dac_y1_(0.0), dac_y2_(0.0), dac_decay_(1.0),
      noise_lfsr_(0), noise_clock_divider_(0), noise_f0_(false),
      noise_prev_f0_(false), noise_counter_(0), walk_cr_cap_(0.0),
      mixer_cf_cap_(0.0), mixer_camp_cap_(0.0), hp1_cap_(0.0), hp2_cap_(0.0),
      total_samples_(0), captured_ring_write_(0), captured_ring_count_(0),
      cumulative_audio_hash_(kFnvOffset), cumulative_audio_peak_(0) {
    trigger_.fill(false);
    captured_ring_.assign(kAudioRingSamples, 0);
    sound_cpu_.connectBus(this);
    reset();
}

void DonkeyKongAudio::installRom(const EmbeddedDonkeyKongRomSet* rom) { rom_ = rom; }

void DonkeyKongAudio::reset() { resetInternal(false); }
void DonkeyKongAudio::powerOnReset() { resetInternal(true); }

void DonkeyKongAudio::resetInternal(bool powerOn) {
    command_latch_ = 0;
    trigger_.fill(false);
    virtual_p2_ = 0;
    dac_value_ = 0;
    bus_output_ = 0xff;
    irq_line_ = false;
    sound_cycle_phase_ = 0;
    source_clock_phase_ = 0;

    dac_x1_ = dac_x2_ = dac_y1_ = dac_y2_ = 0.0;
    dac_decay_ = 1.0;
    noise_lfsr_ = 0;
    noise_clock_divider_ = 0;
    noise_f0_ = noise_prev_f0_ = false;
    noise_counter_ = 0;

    stomp_mod_ = RcdModState();
    stomp_rc2_ = Rcd2State();
    stomp_integrator_ = RcIntegrateState();
    jump_inv_ = InverterOscState();
    jump_cv_mix_ = CustomMixerState();
    jump_555_ = Astable555State();
    jump_mod_ = RcdModState();
    jump_rc2_ = Rcd2State();
    jump_integrator_ = RcIntegrateState();
    walk_inv_ = InverterOscState();
    walk_cv_mix_ = CustomMixerState();
    walk_555_ = Astable555State();
    walk_mod_ = RcdModState();
    walk_cr_cap_ = 0.0;
    mixer_cf_cap_ = mixer_camp_cap_ = 0.0;
    amp_integrator_ = RcIntegrateState();
    hp1_cap_ = hp2_cap_ = 0.0;

    total_samples_ = 0;
    if (captured_ring_.size() != kAudioRingSamples) captured_ring_.assign(kAudioRingSamples, 0);
    captured_ring_write_ = 0;
    captured_ring_count_ = 0;
    cumulative_audio_hash_ = kFnvOffset;
    cumulative_audio_peak_ = 0;
    sound_cpu_.connectBus(this);
    if (powerOn) sound_cpu_.powerOnReset();
    else sound_cpu_.reset();
    sound_cpu_.setIrqLine(false);
}

void DonkeyKongAudio::setSoundCommand(u8 value) { command_latch_ = static_cast<u8>(value & 0x0f); }

void DonkeyKongAudio::setTrigger(int index, bool active) {
    if (index < 0 || index >= 8) return;
    trigger_[static_cast<std::size_t>(index)] = active;
}

void DonkeyKongAudio::setIrqLine(bool asserted) {
    irq_line_ = asserted;
    sound_cpu_.setIrqLine(asserted);
}

bool DonkeyKongAudio::mainStatusBit() const { return (virtual_p2_ & 0x10) == 0; }

u8 DonkeyKongAudio::programRead(u16 address) {
    if (!rom_) return 0xff;
    return rom_->sound[static_cast<std::size_t>(address & 0x0fff)];
}

u8 DonkeyKongAudio::externalRead(u8 address) {
    if (!rom_) return 0xff;
    const u8 page = static_cast<u8>(virtual_p2_ & 0x47);
    if (page & 0x40) return static_cast<u8>((command_latch_ & 0x0f) ^ 0x0f);
    const std::size_t off = static_cast<std::size_t>(0x1000u +
                             (static_cast<unsigned>(page & 7u) << 8) + address);
    return off < rom_->sound.size() ? rom_->sound[off] : 0xff;
}

void DonkeyKongAudio::externalWrite(u8, u8) {}
u8 DonkeyKongAudio::busRead() { return externalRead(0); }
void DonkeyKongAudio::busWrite(u8 value) { bus_output_ = value; }

u8 DonkeyKongAudio::portRead(int port, u8 latch) {
    if (port == 1) return latch;
    if (port != 2) return 0xff;
    u8 value = virtual_p2_;
    if (trigger_[3]) value |= 0x20; else value &= static_cast<u8>(~0x20);
    value ^= 0x20;
    return value;
}

void DonkeyKongAudio::portWrite(int port, u8 value) {
    if (port == 1) { dac_value_ = value; return; }
    if (port == 2) virtual_p2_ = value;
}

bool DonkeyKongAudio::testRead(int test) {
    if (test == 0) return !trigger_[5];
    if (test == 1) return !trigger_[4];
    return true;
}

void DonkeyKongAudio::advanceSoundCpuOneSample() {
    // 6 MHz / 15 = 400 kHz and 400000 / 192000 reduces exactly to 25/12.
    // The signed phase may go negative when an instruction straddles a sample
    // boundary; this is intentional and mirrors the previous budget scheduler
    // without floating-point drift.
    sound_cycle_phase_ += 25;
    while (sound_cycle_phase_ >= 12) {
        const int used = std::max(1, sound_cpu_.step());
        sound_cycle_phase_ -= static_cast<s64>(used) * 12;
    }
}

double DonkeyKongAudio::parallelR(double a, double b) {
    if (a <= 0.0 || b <= 0.0) return 0.0;
    return (a * b) / (a + b);
}

double DonkeyKongAudio::voltageDivider(double rTop, double rBottom) {
    const double d = rTop + rBottom;
    return d > 0.0 ? rBottom / d : 0.0;
}

double DonkeyKongAudio::rcCoeff(double resistance, double capacitance) {
    if (resistance <= 0.0 || capacitance <= 0.0) return 1.0;
    return 1.0 - std::exp(-kDt / (resistance * capacitance));
}

double DonkeyKongAudio::stepRcdMod(RcdModState& s, double in1, double in2,
                                    double r1, double r2, double r3, double r4,
                                    double c, double vp) {
    if (!s.prepared) {
        for (int m1=0;m1<2;++m1) {
            const double rc = m1 ? r2 : (r1+r2);
            s.clamp_coeff[m1] = rcCoeff(rc,c);
            s.out_gain[m1] = (rc+r4)>0.0 ? r4/(rc+r4) : 0.0;
            for (int m2=0;m2<2;++m2) {
                const double rc2 = m2 ? parallelR(r3,r4) : r4;
                const int idx=(m1<<1)|m2;
                s.normal_coeff[idx]=rcCoeff(rc+rc2,c);
                s.vd_gain[idx]=(rc+rc2)>0.0 ? rc2/(rc+rc2) : 0.0;
            }
        }
        s.prepared=true;
    }
    const int mod1 = in1 > 0.5 ? 1 : 0;
    const int mod2 = in2 > 0.6 ? 1 : 0;
    const int idx=(mod1<<1)|mod2;
    const double u = mod1 ? 0.0 : vp;
    const double diff0 = u - s.vcap;
    const double vD = diff0 * s.vd_gain[idx];

    if (vD < -0.6) {
        const double diff = (u + 0.6 - s.vcap) * s.clamp_coeff[mod1];
        s.vcap += diff;
        return mod2 ? 0.0 : -0.6;
    }

    s.vcap += diff0 * s.normal_coeff[idx];
    return mod2 ? 0.0 : (u - s.vcap) * s.out_gain[mod1];
}

double DonkeyKongAudio::stepRcd2(Rcd2State& s, bool sw, double in0, double r0,
                                  double in1, double r1, double c) {
    if (!s.prepared) {
        s.coeff[0]=rcCoeff(r0,c);
        s.coeff[1]=rcCoeff(r1,c);
        s.prepared=true;
    }
    const int idx=sw?1:0;
    const double target = sw ? in1 : in0;
    s.vout += (target - s.vout) * s.coeff[idx];
    return s.vout;
}

double DonkeyKongAudio::stepRcIntegrate(RcIntegrateState& s, double input,
                                         double r1, double r2, double r3,
                                         double c, double vp, int type) {
    if (!s.prepared) {
        s.gain = voltageDivider(r1,r2);
        const double r = (r2 > 0.0 ? (r1/r2)*r3 : 0.0) + r1 + r3;
        s.f = voltageDivider(r3,r2);
        const double exponent0 = -r * s.f * c;
        const double exponent1 = -(r1+r2) * c;
        s.exp0 = exponent0 != 0.0 ? std::exp(kDt/exponent0) : 0.0;
        s.exp1 = exponent1 != 0.0 ? std::exp(kDt/exponent1) : 0.0;
        s.cexp0 = exponent0 != 0.0 ? c/exponent0*s.exp0 : 0.0;
        s.cexp1 = exponent1 != 0.0 ? c/exponent1*s.exp1 : 0.0;
        const double ies=7.0e-15, alpha=0.99, kt=0.026;
        s.iqc07 = alpha*ies*safeExp(0.7/kt-1.0);
        s.prepared=true;
    }

    double iQ=0.0, iC=0.0, RG=1.0e30, vE=0.0;
    if (input - 0.7 < s.vcap * s.gain) {
        double diff=-s.vcap;
        iC=s.cexp1*diff;
        diff-=diff*s.exp1;
        s.vcap+=diff;
        vE=s.vcap*s.gain;
        if (std::fabs(iC)>1.0e-30) RG=vE/iC;
    } else {
        double diff=(vp-s.vce)*s.f-s.vcap;
        iC=-s.cexp0*diff;
        diff-=diff*s.exp0;
        s.vcap+=diff;
        if (r2>0.0) iQ=iC+(iC*r1+s.vcap)/r2;
        if (std::fabs(iQ)>1.0e-30) RG=(vp-s.vce)/iQ;
        if (std::fabs(RG)>1.0e-30 && std::isfinite(RG))
            vE=(RG-r3)/RG*(vp-s.vce);
    }

    const double ies=7.0e-15, alpha=0.99, kt=0.026;
    double iQc;
    if (input > 0.7 + vE) {
        vE=input-0.7;
        iQc=s.iqc07;
    } else {
        iQc=alpha*ies*safeExp((input-vE)/kt-1.0);
    }

    double nextVce=vp-0.1;
    if (std::isfinite(RG)) nextVce=std::min(vp-0.1,vp-RG*iQc);
    nextVce=std::max(nextVce,0.1);
    const double damped=vp-vE-iQ*r3;
    s.vce=0.1*nextVce+0.9*damped;
    if (!std::isfinite(s.vce)) s.vce=0.1;
    if (!std::isfinite(s.vcap)) s.vcap=0.0;

    if (type==1) return s.vcap;
    if (type==2) return vE;
    return std::max(0.0,vp-iQ*r3);
}

double DonkeyKongAudio::stepInverterOsc(InverterOscState& s, bool type2,
                                         double rc, double rp, double c) {
    const double vB=5.0, clamp=0.1;
    if (!s.prepared) {
        s.coeff_unclamped=rcCoeff(rc,c);
        s.coeff_clamped=rcCoeff(parallelR(rc,rp),c);
        s.prepared=true;
    }
    const InverterTransferTable& table=inverterTransferTable();
    double vI=s.vcap+s.vg2old;
    double vG1=0.0,vG2=0.0,vG3=0.0;
    if (!type2) {
        vG1=table.sample(vI);
        vG2=table.sample(vG1);
        vG3=table.sample(vG2);
    } else {
        vG3=table.sample(vI);
        vG2=table.sample(vG3);
    }

    bool clamped=false;
    if (vI < -clamp) { vI=-clamp; clamped=true; }
    else if (vI > vB+clamp) { vI=vB+clamp; clamped=true; }

    double diff;
    if (clamped) {
        const double ratio=rp/(rp+rc);
        diff=vG3*ratio-(s.vcap+vG2)+vI*(1.0-ratio);
        diff*=s.coeff_clamped;
    } else {
        diff=vG3-(s.vcap+vG2);
        diff*=s.coeff_unclamped;
    }
    s.vcap+=diff;
    s.vg2old=vG2;
    return vG3;
}

double DonkeyKongAudio::stepCustomMixer(CustomMixerState& s, bool in1, double in2,
                                         double r1, double r2, double r3, double r4,
                                         double c, double vp) {
    if (!s.prepared) {
        const double cvR=parallelR(5000.0,10000.0);
        for (int state=0;state<2;++state) {
            s.i_in1[state]=state ? 0.0 : vp/(r1+r2);
            const double rIn=state ? parallelR(r2,r3) : parallelR(r1+r2,r3);
            s.r_total[state]=parallelR(rIn+r4,cvR);
            s.coeff[state]=rcCoeff(s.r_total[state],c);
        }
        s.prepared=true;
    }
    const int state=in1?1:0;
    double iTotal=vp/5000.0+s.i_in1[state]+in2/r3;
    s.out+=(iTotal*s.r_total[state]-s.out)*s.coeff[state];
    return s.out;
}

double DonkeyKongAudio::step555Cv(Astable555State& s, double control,
                                   double r1, double r2, double c) {
    control=std::max(0.25,std::min(5.0,control));
    const double threshold=control;
    const double trigger=control*0.5;
    const double highV=4.5;
    if (!s.prepared) {
        s.tau_charge=(r1+r2)*c;
        s.tau_discharge=r2*c;
        s.exp_charge_full=std::exp(-kDt/s.tau_charge);
        s.exp_discharge_full=std::exp(-kDt/s.tau_discharge);
        s.prepared=true;
    }
    if (s.vcap>=threshold) s.charging=false;
    if (s.vcap<=trigger) s.charging=true;

    // Fast exact path: nearly every sample does not cross a threshold. Determine
    // that from the full-step capacitor value first, reserving log/exp work for
    // the relatively rare sample containing an actual 555 transition.
    if (s.charging) {
        const double next=5.0+(s.vcap-5.0)*s.exp_charge_full;
        if (next<=threshold) { s.vcap=next; return highV; }
    } else {
        const double next=s.vcap*s.exp_discharge_full;
        if (next>=trigger) { s.vcap=next; return 0.0; }
    }

    double remain=kDt;
    double highTime=0.0;
    int guard=0;
    while (remain>1.0e-15 && guard++<16) {
        if (s.charging) {
            const double denom=5.0-s.vcap;
            double hit=std::numeric_limits<double>::infinity();
            if (denom>0.0 && threshold<5.0)
                hit=-s.tau_charge*std::log((5.0-threshold)/denom);
            if (!(hit>=0.0) || !std::isfinite(hit) || hit>remain) {
                s.vcap=5.0+(s.vcap-5.0)*std::exp(-remain/s.tau_charge);
                highTime+=remain; remain=0.0;
            } else {
                s.vcap=threshold; highTime+=hit; remain-=hit; s.charging=false;
            }
        } else {
            double hit=std::numeric_limits<double>::infinity();
            if (s.vcap>0.0 && trigger>0.0)
                hit=-s.tau_discharge*std::log(trigger/s.vcap);
            if (!(hit>=0.0) || !std::isfinite(hit) || hit>remain) {
                s.vcap*=std::exp(-remain/s.tau_discharge); remain=0.0;
            } else {
                s.vcap=trigger; remain-=hit; s.charging=true;
            }
        }
    }
    return highV*(highTime/kDt);
}

double DonkeyKongAudio::stepCrFilter(double input, double r, double c, double& cap) {
    const double out = input - cap;
    cap += out * rcCoeff(r, c);
    return out;
}

double DonkeyKongAudio::filterDac(double inputVolts) {
    const bool dischargeInv=(virtual_p2_&0x80)==0;
    static const double decayMul=std::exp(-1.0/(R20*C32*static_cast<double>(DonkeyKongTiming::AudioSampleRateHz)));
    if (dischargeInv) dac_decay_*=decayMul; else dac_decay_=1.0;
    const double node71=inputVolts*(dischargeInv?dac_decay_:1.0);

    struct Coeff { double b0,b1,b2,a1,a2; Coeff() {
        const double sr=static_cast<double>(DonkeyKongTiming::AudioSampleRateHz);
        const double r1=5600.0,r2=5600.0,c1=22.0e-9,c2=10.0e-9;
        const double fc=1.0/(2.0*kPi*std::sqrt(c1*c2*r1*r2));
        const double q=std::sqrt(c1*c2*r1*r2)/(c2*(r1+r2));
        const double damping=1.0/q;
        const double wc=sr*2.0*std::tan(kPi*fc/sr);
        const double two=2.0*sr;
        const double den=two*two+damping*wc*two+wc*wc;
        b0=wc*wc/den; b1=2.0*b0; b2=b0;
        a1=2.0*(-two*two+wc*wc)/den;
        a2=(two*two-damping*wc*two+wc*wc)/den;
    }};
    static const Coeff c;
    const double y=-c.a1*dac_y1_-c.a2*dac_y2_+c.b0*node71+c.b1*dac_x1_+c.b2*dac_x2_;
    dac_x2_=dac_x1_; dac_x1_=node71; dac_y2_=dac_y1_; dac_y1_=y;
    return y;
}

void DonkeyKongAudio::stepNoiseClock() {
    // CLOCK_2VF is exactly 4 kHz and the analog integration stream is exactly
    // 192 kHz, so one LFSR clock occurs every 48 samples. Integer division is
    // both faster and more accurate than accumulating a binary floating phase.
    if (++noise_clock_divider_ < 48u) return;
    noise_clock_divider_ = 0;
    noise_prev_f0_ = noise_f0_;
    noise_f0_ = (((noise_lfsr_ >> 10) ^ (noise_lfsr_ >> 23)) & 1u) != 0;
    const u32 feedback = noise_f0_ ? 0u : 1u;
    noise_lfsr_ = ((noise_lfsr_ << 1) | feedback) & 0x00ffffffu;
    if (!noise_prev_f0_ && noise_f0_)
        noise_counter_ = static_cast<u8>((noise_counter_ + 1u) & 7u);
}

double DonkeyKongAudio::synthStomp() {
    const double sound2Inv = trigger_[2] ? 0.0 : 1.0;
    const double n15 = stepRcdMod(stomp_mod_, sound2Inv, 0.0, R10, 0.0, 0.0, R9, C21, kVp);
    const bool n16 = n15 > 0.6;
    const double n17 = stepRcd2(stomp_rc2_, n16, kVp, R8+R7, 0.0, R7, C20);
    const double n13 = noise_counter_ > 3 ? kVp : 0.0;
    const double n20 = std::max(0.0, std::max(n17-kDiode0, n13-kDiode1));
    const double n22 = stepRcIntegrate(stomp_integrator_, n20, R5,
                                       parallelR(R4+R3,R6), 0.0, C19, kVp, 1);
    return n22 * R3/(R3+R4);
}

double DonkeyKongAudio::synthJump() {
    const double inv = stepInverterOsc(jump_inv_, false, R38, R39, C26);
    const bool sound1Inv = !trigger_[1];
    const double cv = stepCustomMixer(jump_cv_mix_, sound1Inv, inv,
                                      R32,R50,R51,R49,C24,kVp);
    const double vco = step555Cv(jump_555_, cv, 47000.0,27000.0,47.0e-9);
    const double n33 = stepRcdMod(jump_mod_, sound1Inv?1.0:0.0, 0.0,
                                  R32,0.0,0.0,R31,C18,kVp);
    const bool n34 = n33 > 0.6;
    const double n35 = stepRcd2(jump_rc2_, n34, kVp, R30+R29, 0.0, R29, C17);
    const double n38 = std::max(0.0, std::max(n35-kDiode0, vco-kDiode1));
    const double n39 = stepRcIntegrate(jump_integrator_, n38, R27,
                                       parallelR(R28,R26+R25),0.0,C16,kVp,1);
    return n39 * R25/(R26+R25);
}

double DonkeyKongAudio::synthWalk() {
    const double inv = stepInverterOsc(walk_inv_, true, R47, R48, C30);
    const bool sound0Inv = !trigger_[0];
    const double cv = stepCustomMixer(walk_cv_mix_, sound0Inv, inv,
                                      R36,R45,R46,R44,C29,kVp);
    const double vco = step555Cv(walk_555_, cv,47000.0,27000.0,33.0e-9);
    const double n60 = stepRcdMod(walk_mod_, sound0Inv?1.0:0.0, vco,
                                  R36,R18,R35,R17,C25,kVp);
    static const double walkCrCoeff=rcCoeff(R15+R16,C23);
    const double n61=n60-walk_cr_cap_;
    walk_cr_cap_+=n61*walkCrCoeff;
    return n61*R15/(R15+R16);
}

double DonkeyKongAudio::finalMixer(double stomp, double jump, double dac, double walk) {
    static const double conductance=1.0/R2+1.0/R24+1.0/R1+1.0/R14+1.0/10000.0;
    static const double rTotal=1.0/conductance;
    static const double cfCoeff=rcCoeff(rTotal,C159);
    static const double campCoeff=rcCoeff(100000.0,C12);
    const double current=stomp/R2+jump/R24+dac/R1+walk/R14;
    double v=current*rTotal;
    mixer_cf_cap_+=(v-mixer_cf_cap_)*cfCoeff;
    v=mixer_cf_cap_;
    const double hp=v-mixer_camp_cap_;
    mixer_camp_cap_+=hp*campCoeff;
    return hp;
}

double DonkeyKongAudio::outputAmplifier(double input) {
    static const double hp1Coeff=rcCoeff(50000.0,C13);
    static const double hp2Coeff=rcCoeff(1000.0,4.7e-6);
    const double biased=input+5.0*43.0/(100.0+43.0);
    double v=stepRcIntegrate(amp_integrator_,biased,0.0,150.0,1000.0,33.0e-6,kVp,3);
    double out=v-hp1_cap_; hp1_cap_+=out*hp1Coeff; v=out;
    out=v-hp2_cap_; hp2_cap_+=out*hp2Coeff;
    return out;
}

double DonkeyKongAudio::clampUnit(double value) {
    return std::max(-1.0,std::min(1.0,value));
}

void DonkeyKongAudio::generateOneSample() {
    if (captured_ring_.empty()) captured_ring_.assign(kAudioRingSamples,0);

    advanceSoundCpuOneSample();
    stepNoiseClock();

    const double stomp=synthStomp();
    const double jump=synthJump();
    const double walk=synthWalk();
    const double dacVolts=static_cast<double>(dac_value_)*(kVp/256.0);
    const double dac=filterDac(dacVolts);
    const double mixed=finalMixer(stomp,jump,dac,walk);
    const double outVolts=outputAmplifier(mixed);

    const double normalized=clampUnit(outVolts*(3.41/5.0));
    int sample=static_cast<int>(std::lrint(normalized*32767.0));
    sample=std::max(-32768,std::min(32767,sample));
    const s16 pcm=static_cast<s16>(sample);

    captured_ring_[captured_ring_write_]=pcm;
    captured_ring_write_=(captured_ring_write_+1)%captured_ring_.size();
    if (captured_ring_count_<captured_ring_.size()) ++captured_ring_count_;

    const unsigned u=static_cast<unsigned>(static_cast<u16>(pcm));
    cumulative_audio_hash_^=static_cast<u64>(u&0xffu); cumulative_audio_hash_*=kFnvPrime;
    cumulative_audio_hash_^=static_cast<u64>((u>>8)&0xffu); cumulative_audio_hash_*=kFnvPrime;
    const int av=sample<0?-sample:sample;
    if (av>cumulative_audio_peak_) cumulative_audio_peak_=av;
    ++total_samples_;
}

void DonkeyKongAudio::advanceCpuClocks(int cpuClocks) {
    if (cpuClocks<=0) return;
    // 3.072 MHz / 192 kHz = exactly 16. Keeping this clock in integer
    // units makes the sound board phase-stable indefinitely and, unlike the
    // old frame batch, exposes main-board latch changes at their true time.
    source_clock_phase_ += cpuClocks;
    while (source_clock_phase_>=16) {
        source_clock_phase_-=16;
        generateOneSample();
    }
}

void DonkeyKongAudio::generateFrame() {
    // Retained only for isolated audio tests. Live emulation calls
    // advanceCpuClocks() continuously from Emulator::advanceMachineTime().
    for (u64 i=0;i<DonkeyKongTiming::AudioSamplesPerFrame;++i)
        generateOneSample();
}

void DonkeyKongAudio::copySamplesSince(u64 cursor, std::vector<s16>& out, u64& nextCursor) const {
    const u64 retained=static_cast<u64>(captured_ring_count_);
    const u64 base=total_samples_>=retained?total_samples_-retained:0;
    u64 start=cursor<base?base:cursor;
    if (start>total_samples_) start=total_samples_;
    const std::size_t n=static_cast<std::size_t>(total_samples_-start);
    out.resize(n);
    if (n!=0 && !captured_ring_.empty()) {
        const std::size_t oldest=(captured_ring_write_+captured_ring_.size()-captured_ring_count_)%captured_ring_.size();
        const std::size_t offset=static_cast<std::size_t>(start-base);
        std::size_t pos=(oldest+offset)%captured_ring_.size();
        const std::size_t first=std::min(n,captured_ring_.size()-pos);
        std::copy(captured_ring_.begin()+static_cast<std::ptrdiff_t>(pos),
                  captured_ring_.begin()+static_cast<std::ptrdiff_t>(pos+first),out.begin());
        if (first<n)
            std::copy(captured_ring_.begin(),captured_ring_.begin()+static_cast<std::ptrdiff_t>(n-first),
                      out.begin()+static_cast<std::ptrdiff_t>(first));
    }
    nextCursor=total_samples_;
}

} // namespace board_donkeykong
