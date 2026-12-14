#include "Bus.h"
#include "../audio/PacmanAudio.h"
#include "../input/PacmanInput.h"
#include "../video/DigDugVideo.h"
#include "../cpu/Z80.h"
#include <algorithm>
#include <cstring>

namespace board_digdug {

DigDugCpuBus::DigDugCpuBus() : board_(0), cpu_index_(0) {}
void DigDugCpuBus::connect(Bus* board, int cpuIndex) { board_ = board; cpu_index_ = cpuIndex; }
u8 DigDugCpuBus::read8(u16 a) { return board_ ? board_->read8(cpu_index_, a) : 0xff; }
void DigDugCpuBus::write8(u16 a, u8 v) { if (board_) board_->write8(cpu_index_, a, v); }
u8 DigDugCpuBus::ioRead(u16 p) { return board_ ? board_->ioRead(cpu_index_, p) : 0xff; }
void DigDugCpuBus::ioWrite(u16 p, u8 v) { if (board_) board_->ioWrite(cpu_index_, p, v); }
u8 DigDugCpuBus::interruptAcknowledge(u8 v) { return board_ ? board_->interruptAcknowledge(cpu_index_, v) : v; }

Bus::Bus()
    : video_(0), audio_(0), input_(0), earom_address_(0), earom_data_latch_(0xff),
      earom_control_(0), earom_clock_(false), io06_control_(0), io53_count_(0),
      io06_control_writes_(0), io06_data_reads_(0), io06_data_writes_(0),
      watchdog_writes_(0), coin_counter_pulses_(0), coin_lockout_(false) {
    cpus_[0] = cpus_[1] = cpus_[2] = 0;
    for (int i=0;i<3;++i) cpu_bus_[i].connect(this,i);
    main_rom_.fill(0xff); sub_rom_.fill(0xff); sound_rom_.fill(0xff);
    reset(true);
}

void Bus::connect(DigDugVideo* v, PacmanAudio* a, PacmanInput* i, Z80* c0, Z80* c1, Z80* c2) {
    video_=v; audio_=a; input_=i; cpus_[0]=c0; cpus_[1]=c1; cpus_[2]=c2;
}

bool Bus::installProgramROMs(const std::vector<u8>& a, const std::vector<u8>& b, const std::vector<u8>& c) {
    if (a.size()!=main_rom_.size() || b.size()!=sub_rom_.size() || c.size()!=sound_rom_.size()) return false;
    std::copy(a.begin(),a.end(),main_rom_.begin());
    std::copy(b.begin(),b.end(),sub_rom_.begin());
    std::copy(c.begin(),c.end(),sound_rom_.begin());
    return true;
}

void Bus::resetCustomIO() {
    std::memset(&io51_,0,sizeof(io51_));
    io51_.coins_per_cred[0]=1; io51_.coins_per_cred[1]=1;
    io51_.creds_per_coin[0]=1; io51_.creds_per_coin[1]=1;
    io53_count_=0;
    io06_control_=0;
}

void Bus::reset(bool cold) {
    ram0_video_.fill(0); ram0_work_.fill(0); object_ram_.fill(0); position_ram_.fill(0); flip_ram_.fill(0);
    misc_latch_.fill(0); video_latch_.fill(0);
    resetCustomIO();
    if (cold) earom_.fill(0xff);
    earom_address_=0; earom_data_latch_=0xff; earom_control_=0; earom_clock_=false;
    io06_control_writes_=io06_data_reads_=io06_data_writes_=0;
    watchdog_writes_=0; coin_counter_pulses_=0; coin_lockout_=false;
    if (audio_) { audio_->reset(); audio_->setEnabled(true); }
    if (video_) video_->setLatches(video_latch_);
}

BusStateSnapshot Bus::captureState() const {
    BusStateSnapshot s;
    s.ram0_video=ram0_video_; s.ram0_work=ram0_work_; s.object_ram=object_ram_;
    s.position_ram=position_ram_; s.flip_ram=flip_ram_; s.misc_latch=misc_latch_; s.video_latch=video_latch_;
    s.earom=earom_; s.earom_address=earom_address_; s.earom_data_latch=earom_data_latch_;
    s.earom_control=earom_control_; s.earom_clock=earom_clock_; s.io06_control=io06_control_;
    s.io51_lastcoins=io51_.lastcoins; s.io51_lastbuttons=io51_.lastbuttons; s.io51_credits=io51_.credits;
    for(int i=0;i<2;++i){s.io51_coins[i]=io51_.coins[i];s.io51_coins_per_cred[i]=io51_.coins_per_cred[i];s.io51_creds_per_coin[i]=io51_.creds_per_coin[i];}
    s.io51_in_count=io51_.in_count; s.io51_mode=io51_.mode; s.io51_coincred_mode=io51_.coincred_mode; s.io51_remap_joy=io51_.remap_joy;
    s.io53_count=io53_count_; s.io06_control_writes=io06_control_writes_; s.io06_data_reads=io06_data_reads_;
    s.io06_data_writes=io06_data_writes_; s.watchdog_writes=watchdog_writes_; s.coin_counter_pulses=coin_counter_pulses_;
    s.coin_lockout=coin_lockout_;
    return s;
}

void Bus::restoreState(const BusStateSnapshot& s) {
    ram0_video_=s.ram0_video; ram0_work_=s.ram0_work; object_ram_=s.object_ram; position_ram_=s.position_ram; flip_ram_=s.flip_ram;
    misc_latch_=s.misc_latch; video_latch_=s.video_latch; earom_=s.earom; earom_address_=s.earom_address;
    earom_data_latch_=s.earom_data_latch; earom_control_=s.earom_control; earom_clock_=s.earom_clock; io06_control_=s.io06_control;
    io51_.lastcoins=s.io51_lastcoins; io51_.lastbuttons=s.io51_lastbuttons; io51_.credits=s.io51_credits;
    for(int i=0;i<2;++i){io51_.coins[i]=s.io51_coins[i];io51_.coins_per_cred[i]=s.io51_coins_per_cred[i];io51_.creds_per_coin[i]=s.io51_creds_per_coin[i];}
    io51_.in_count=s.io51_in_count; io51_.mode=s.io51_mode; io51_.coincred_mode=s.io51_coincred_mode; io51_.remap_joy=s.io51_remap_joy;
    io53_count_=s.io53_count; io06_control_writes_=s.io06_control_writes; io06_data_reads_=s.io06_data_reads; io06_data_writes_=s.io06_data_writes;
    watchdog_writes_=s.watchdog_writes; coin_counter_pulses_=s.coin_counter_pulses; coin_lockout_=s.coin_lockout;
    if(video_) video_->setLatches(video_latch_);
}

u8 Bus::peek8(int cpu, u16 a) const {
    if (a < 0x4000) {
        if (cpu==0) return main_rom_[a];
        if (cpu==1) return a < 0x2000 ? sub_rom_[a] : 0xff;
        if (cpu==2) return a < 0x1000 ? sound_rom_[a] : 0xff;
    }
    if (a>=0x8000 && a<=0x83ff) return ram0_video_[a-0x8000];
    if (a>=0x8400 && a<=0x87ff) return ram0_work_[a-0x8400];
    if (a>=0x8800 && a<=0x8bff) return object_ram_[a-0x8800];
    if (a>=0x9000 && a<=0x93ff) return position_ram_[a-0x9000];
    if (a>=0x9800 && a<=0x9bff) return flip_ram_[a-0x9800];
    if (a>=0xb800 && a<=0xb83f) return earom_[earom_address_ & 0x3f];
    if (a==0x7100) return io06_control_;
    return 0xff;
}

u8 Bus::read8(int cpu, u16 a) {
    if (a>=0x7000 && a<=0x70ff) return read06Data();
    if (a==0x7100) return io06_control_;
    if (a>=0xb800 && a<=0xb83f) return earom_[earom_address_ & 0x3f];
    return peek8(cpu,a);
}

void Bus::writeMiscLatch(int bit, bool state) {
    if (bit<0 || bit>7) return;
    const bool old = misc_latch_[bit]!=0;
    misc_latch_[bit] = state ? 1 : 0;
    if (bit==0 && !state && cpus_[0]) cpus_[0]->clearIrq();
    if (bit==1 && !state && cpus_[1]) cpus_[1]->clearIrq();
    if (bit==3 && old != state) {
        // 08XX bus controller reset line: low holds subordinate CPUs and custom I/O in reset.
        if (!state) {
            if (cpus_[1]) cpus_[1]->reset();
            if (cpus_[2]) cpus_[2]->reset();
            resetCustomIO();
        }
    }
}

void Bus::writeVideoLatch(int bit, bool state) {
    if (bit<0 || bit>7) return;
    video_latch_[bit] = state ? 1 : 0;
    if (video_) video_->setLatches(video_latch_);
}

void Bus::write8(int /*cpu*/, u16 a, u8 v) {
    if (a>=0x6800 && a<=0x681f) { if (audio_) audio_->writeRegister(static_cast<u8>(a&0x1f),v); return; }
    if (a>=0x6820 && a<=0x6827) { writeMiscLatch(a&7, (v&1)!=0); return; }
    if (a==0x6830) { ++watchdog_writes_; return; }
    if (a>=0x7000 && a<=0x70ff) { write06Data(v); return; }
    if (a==0x7100) { write06Control(v); return; }
    if (a>=0x8000 && a<=0x83ff) { ram0_video_[a-0x8000]=v; return; }
    if (a>=0x8400 && a<=0x87ff) { ram0_work_[a-0x8400]=v; return; }
    if (a>=0x8800 && a<=0x8bff) { object_ram_[a-0x8800]=v; return; }
    if (a>=0x9000 && a<=0x93ff) { position_ram_[a-0x9000]=v; return; }
    if (a>=0x9800 && a<=0x9bff) { flip_ram_[a-0x9800]=v; return; }
    if (a>=0xa000 && a<=0xa007) { writeVideoLatch(a&7,(v&1)!=0); return; }
    if (a>=0xb800 && a<=0xb83f) { earom_address_=static_cast<u8>(a&0x3f); earom_data_latch_=v; return; }
    if (a==0xb840) { writeEaromControl(v); return; }
}

u8 Bus::ioRead(int, u16) { return 0xff; }
void Bus::ioWrite(int, u16, u8) {}
u8 Bus::interruptAcknowledge(int, u8 requestedVector) { return requestedVector; }

void Bus::writeEaromControl(u8 v) {
    const bool newClock=(v&1)!=0;
    // ER2055 pin mapping used by Dig Dug: CS1=bit3, C1=!bit1, C2=bit2.
    // Commit on a selected write-mode rising clock. This is sufficient for the
    // game's high-score path while preserving the externally clocked behavior.
    if (!earom_clock_ && newClock && (v&0x08) && !(v&0x02) && (v&0x04))
        earom_[earom_address_&0x3f]=earom_data_latch_;
    earom_clock_=newClock; earom_control_=v;
}

void Bus::write06Control(u8 v) {
    io06_control_=v;
    ++io06_control_writes_;
}

u8 Bus::read06Data() {
    ++io06_data_reads_;
    u8 r=0xff;
    const u8 select=io06_control_&0x0f;
    if (select&0x01) r &= read51();
    if (select&0x02) r &= read53();
    return r;
}

void Bus::write06Data(u8 v) {
    ++io06_data_writes_;
    const u8 select=io06_control_&0x0f;
    if (select&0x01) write51(v);
    // 53XX is input-only for Dig Dug.
}

void Bus::io06NmiPulse() {
    if (io06Active() && cpus_[0]) cpus_[0]->requestNmi();
}

void Bus::write51(u8 data) {
    data &= 7;
    if (io51_.coincred_mode) {
        switch (io51_.coincred_mode--) {
            case 4: io51_.coins_per_cred[0]=data; break;
            case 3: io51_.creds_per_coin[0]=data; break;
            case 2: io51_.coins_per_cred[1]=data; break;
            case 1: io51_.creds_per_coin[1]=data; break;
        }
        return;
    }
    switch(data) {
        case 0: break;
        case 1: io51_.coincred_mode=4; io51_.credits=0; break;
        case 2: io51_.mode=1; io51_.in_count=0; break;
        case 3: io51_.remap_joy=0; break;
        case 4: io51_.remap_joy=1; break;
        case 5: io51_.mode=0; io51_.in_count=0; break;
        default: break;
    }
}

u8 Bus::read51() {
    if (!input_) return 0xff;
    static const int joy_map[16] = {0xf,0xe,0xd,0x5,0xc,0x9,0x7,0x6,0xb,0x3,0xa,0x4,0x1,0x2,0x0,0x8};
    // Historical 51XX HLE port order: buttons/start + coins/service first, then joysticks.
    // This is the logical port ordering used by the original Namco MCU program.
    const int p0=input_->readIN1()&0x0f;
    const int p1=(input_->readIN1()>>4)&0x0f;
    const int p2=input_->readIN0()&0x0f;
    const int p3=(input_->readIN0()>>4)&0x0f;

    if (io51_.mode==0) {
        switch((io51_.in_count++)%3) {
            case 0: return static_cast<u8>(p0 | (p1<<4));
            case 1: return static_cast<u8>(p2 | (p3<<4));
            default:return 0;
        }
    }

    switch((io51_.in_count++)%3) {
        case 0: {
            const int in = ~(p0 | (p1<<4));
            const int toggle = in ^ io51_.lastcoins;
            io51_.lastcoins=in;
            if (io51_.coins_per_cred[0]>0) {
                if (io51_.credits>=99) coin_lockout_=true;
                else {
                    coin_lockout_=false;
                    if (toggle&in&0x10) {
                        ++io51_.coins[0]; ++coin_counter_pulses_;
                        if (io51_.coins[0]>=io51_.coins_per_cred[0]) { io51_.credits+=io51_.creds_per_coin[0]; io51_.coins[0]-=io51_.coins_per_cred[0]; }
                    }
                    if (toggle&in&0x20) {
                        ++io51_.coins[1]; ++coin_counter_pulses_;
                        if (io51_.coins[1]>=io51_.coins_per_cred[1]) { io51_.credits+=io51_.creds_per_coin[1]; io51_.coins[1]-=io51_.coins_per_cred[1]; }
                    }
                    if (toggle&in&0x40) ++io51_.credits;
                }
            } else io51_.credits=100;
            if (io51_.mode==1) {
                if (toggle&in&0x04) { if (io51_.credits>=1) { --io51_.credits; io51_.mode=2; } }
                else if (toggle&in&0x08) { if (io51_.credits>=2) { io51_.credits-=2; io51_.mode=2; } }
            }
            if ((~p1)&0x08) return 0xbb;
            return static_cast<u8>((io51_.credits/10)*16 + (io51_.credits%10));
        }
        case 1: {
            int joy=p2&0x0f;
            const int in=~p0;
            const int toggle=in^io51_.lastbuttons;
            io51_.lastbuttons=(io51_.lastbuttons&2)|(in&1);
            if (io51_.remap_joy) joy=joy_map[joy];
            joy |= ((toggle & in & 0x01)^1) << 4;
            joy |= ((in & 0x01)^1) << 5;
            return static_cast<u8>(joy);
        }
        default: {
            int joy=p3&0x0f;
            const int in=~p0;
            const int toggle=in^io51_.lastbuttons;
            io51_.lastbuttons=(io51_.lastbuttons&1)|(in&2);
            if (io51_.remap_joy) joy=joy_map[joy];
            joy |= ((toggle & in & 0x02)^2) << 3;
            joy |= ((in & 0x02)^2) << 4;
            return static_cast<u8>(joy);
        }
    }
}

u8 Bus::read53() {
    if (!input_) return 0xff;
    // Dig Dug straps the 53XX into mode 7: successive reads return the two DIP banks.
    return ((io53_count_++) & 1) ? input_->readDSW2() : input_->readDSW1();
}

} // namespace board_digdug
