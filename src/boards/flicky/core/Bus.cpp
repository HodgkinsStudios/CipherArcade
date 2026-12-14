#include "Bus.h"
#include "../video/FlickyVideo.h"
#include "../audio/FlickyAudio.h"
#include "../input/FlickyInput.h"
#include "../cpu/Z80.h"
#include "Timing.h"
#include <algorithm>
namespace board_flicky {
Bus::Bus():mix_summary_(0),sprite_summary_(0),video_mode_(0),m1_phase_(0),current_machine_cycle_(0),video_dev_(0),audio_(0),input_(0),sound_cpu_(0){rom_data_.fill(0xff);rom_opcode_.fill(0xff);powerOnReset();}
void Bus::connect(FlickyVideo*v,FlickyAudio*a,FlickyInput*i,Z80*s){video_dev_=v;audio_=a;input_=i;sound_cpu_=s;}
void Bus::powerOnReset(){work_.fill(0);sprite_.fill(0);palette_.fill(0);video_.fill(0);mix_collision_.fill(0);sprite_collision_.fill(0);mix_summary_=sprite_summary_=0;reset();}
void Bus::reset() {
    video_mode_ = 0;
    m1_phase_ = 0;
    current_machine_cycle_ = 0;
    pio_mode_.fill(1);              // Z80 PIO reset mode: input
    pio_output_.fill(0);
    pio_input_.fill(0);
    pio_next_.fill(0);              // 0=any, 1=IOR, 2=mask
    pio_icw_.fill(0);
    pio_ior_.fill(0);
    pio_mask_.fill(0xff);
    pio_ready_.fill(false);
    pio_strobe_.fill(false);
    if (video_dev_) video_dev_->setVideoMode(0);
}
void Bus::decrypt3155051(const std::vector<u8>& src){
    static const u8 t[32][4]={
{0x08,0x88,0x00,0x80},{0xa0,0x80,0xa8,0x88},{0x80,0x00,0xa0,0x20},{0x88,0x80,0x08,0x00},
{0xa0,0x80,0xa8,0x88},{0x28,0x08,0x20,0x00},{0x28,0x08,0x20,0x00},{0xa0,0x80,0xa8,0x88},
{0x08,0x88,0x00,0x80},{0x80,0x00,0xa0,0x20},{0x80,0x00,0xa0,0x20},{0x88,0x80,0x08,0x00},
{0x28,0x08,0x20,0x00},{0x28,0x08,0x20,0x00},{0x28,0x08,0x20,0x00},{0x88,0x80,0x08,0x00},
{0x08,0x88,0x00,0x80},{0xa8,0x88,0x28,0x08},{0xa8,0x88,0x28,0x08},{0x80,0x00,0xa0,0x20},
{0x28,0x08,0x20,0x00},{0x88,0x80,0x08,0x00},{0xa8,0x88,0x28,0x08},{0x88,0x80,0x08,0x00},
{0x08,0x88,0x00,0x80},{0x80,0x00,0xa0,0x20},{0xa8,0x88,0x28,0x08},{0x80,0x00,0xa0,0x20},
{0x28,0x08,0x20,0x00},{0x28,0x08,0x20,0x00},{0x08,0x88,0x00,0x80},{0x88,0x80,0x08,0x00}};
    for(int A=0;A<0x8000;++A){u8 s=src[A];int row=(A&1)|(((A>>4)&1)<<1)|(((A>>8)&1)<<2)|(((A>>12)&1)<<3);int col=((s>>3)&1)|(((s>>5)&1)<<1);int xv=0;if(s&0x80){col=3-col;xv=0xa8;}rom_opcode_[A]=(s&~0xa8)|(t[2*row][col]^xv);rom_data_[A]=(s&~0xa8)|(t[2*row+1][col]^xv);}
}
bool Bus::installProgramROM(const std::vector<u8>& r){if(r.size()!=0x8000)return false;decrypt3155051(r);return true;}
u8 Bus::readOpcode(u16 a){if(a<0x8000)return rom_opcode_[a];return read8(a);}
int Bus::opcodeFetchExtraTStates(){m1_phase_=u8((m1_phase_+2)%5);return m1_phase_<=1?1:0;}
int Bus::memoryAccessExtraTStates(u16 a, bool write, u64 cpuTotalCycles) {
    (void)write;
    if (a < 0xe000 || a >= 0xf000) return 0;
    // Original System 1 halts the main Z80 on every VRAM access until the
    // next FIXST slot. This mirrors MAME's 315-5137-derived 3.2-cycle
    // arbitration model, expressed in integer tenths of a 4 MHz T-state.
    const u32 phase = u32((cpuTotalCycles * 10ULL + 16ULL) & 31ULL);
    const u32 untilFixst = 32U - phase;
    return int((untilFixst + 5U) / 10U);
}
u8 Bus::read8(u16 a) {
    if (a < 0x8000) return rom_data_[a];
    if (a < 0xc000) return 0x00; // unpopulated parent-set ROM window
    if (a < 0xd000) return work_[a - 0xc000];
    if (a < 0xd800) return sprite_[a - 0xd000];
    if (a < 0xe000) return palette_[a - 0xd800];
    if (a < 0xf000) return video_[a - 0xe000];

    if (a < 0xf400) {
        renderVideoPartialCurrent();
        const unsigned o = a & 0x3f;
        return u8(mix_collision_[o] | 0x7e | (mix_summary_ << 7));
    }
    if (a < 0xf800) return 0xff;
    if (a < 0xfc00) {
        renderVideoPartialCurrent();
        const unsigned o = a & 0x3ff;
        return u8(sprite_collision_[o] | 0x7e | (sprite_summary_ << 7));
    }
    return 0xff;
}

void Bus::write8(u16 a, u8 v) {
    if (a >= 0xc000 && a < 0xd000) {
        work_[a - 0xc000] = v;
        return;
    }
    if (a >= 0xd000 && a < 0xd800) {
        sprite_[a - 0xd000] = v;
        if (video_dev_) video_dev_->markDirty();
        return;
    }
    if (a >= 0xd800 && a < 0xe000) {
        palette_[a - 0xd800] = v;
        if (video_dev_) video_dev_->markDirty();
        return;
    }
    if (a >= 0xe000 && a < 0xf000) {
        const unsigned off = unsigned(a - 0xe000);
        video_[off] = v;
        if (video_dev_) video_dev_->markVideoRamDirty(off);
        return;
    }
    if (a >= 0xf000 && a < 0xf400) {
        renderVideoPartialCurrent();
        mix_collision_[a & 0x3f] = 0;
        return;
    }
    if (a >= 0xf400 && a < 0xf800) {
        renderVideoPartialCurrent();
        mix_summary_ = 0;
        return;
    }
    if (a >= 0xf800 && a < 0xfc00) {
        renderVideoPartialCurrent();
        sprite_collision_[a & 0x3ff] = 0;
        return;
    }
    if (a >= 0xfc00) {
        renderVideoPartialCurrent();
        sprite_summary_ = 0;
    }
}

void Bus::pioOutputCallback(int p, u8 d) {
    if (p == 0) {
        // PIO port A is the main-to-sound data bus.  ARDY, not the data
        // write itself, drives the sound CPU NMI line.
        (void)d;
    } else {
        video_mode_ = d;
        if (video_dev_) video_dev_->setVideoMode(d);
    }
}

void Bus::pioSetReady(int p, bool state) {
    if (pio_ready_[p] == state) return;
    const bool old = pio_ready_[p];
    pio_ready_[p] = state;
    // On System 1 PIO boards ARDY is wired directly to the sound CPU NMI.
    // Model the low->high transition as the NMI edge seen by the Z80 core.
    if (p == 0 && !old && state && sound_cpu_) sound_cpu_->requestNmi();
}

void Bus::pioStrobe(int p, bool state) {
    // Flicky uses port A in output mode.  A rising STB while RDY is asserted
    // completes the transfer and drops RDY until the main CPU supplies the
    // next byte.  Keep the other modes deterministic for the PIO self-test.
    if (pio_mode_[p] == 0) {
        if (pio_ready_[p] && !pio_strobe_[p] && state) pioSetReady(p, false);
    } else if (pio_mode_[p] == 1) {
        if (!state) pio_input_[p] = 0;
        else if (!pio_strobe_[p] && state) pioSetReady(p, false);
    } else if (pio_mode_[p] == 2) {
        if (pio_ready_[p] && !pio_strobe_[p] && state) pioSetReady(p, false);
    }
    pio_strobe_[p] = state;
}

u8 Bus::pioPortRead(int p) const {
    switch (pio_mode_[p]) {
        case 0: // output
            return pio_output_[p];
        case 2: // bidirectional: external read of PA sees the output latch
            return p == 0 ? pio_output_[p] : 0xff;
        case 3: // bit control: combine externally-driven and output bits
            return u8(pio_ior_[p] | (pio_output_[p] & u8(~pio_ior_[p])));
        case 1: // input
        default:
            return 0xff;
    }
}

u8 Bus::pioDataRead(int p) {
    switch (pio_mode_[p]) {
        case 0: // output
            return pio_output_[p];
        case 1: // input
            pio_input_[p] = 0; // no external input callbacks are connected
            pioSetReady(p, false);
            pioSetReady(p, true);
            return pio_input_[p];
        case 2: // bidirectional (port A only)
            pioSetReady(1, false);
            pioSetReady(1, true);
            return pio_input_[p];
        case 3: // bit control
        default:
            pio_input_[p] = 0;
            return u8((pio_input_[p] & pio_ior_[p]) |
                      (pio_output_[p] & u8(~pio_ior_[p])));
    }
}

void Bus::pioDataWrite(int p, u8 d) {
    switch (pio_mode_[p]) {
        case 0: // output
            pioSetReady(p, false);
            pio_output_[p] = d;
            pioOutputCallback(p, d);
            pioSetReady(p, true);
            break;
        case 1: // input: output latch still captures writes
            pio_output_[p] = d;
            break;
        case 2: // bidirectional
            pioSetReady(p, false);
            pio_output_[p] = d;
            if (!pio_strobe_[p]) pioOutputCallback(p, d);
            pioSetReady(p, true);
            break;
        case 3: // bit control
        default:
            pio_output_[p] = d;
            pioOutputCallback(p, u8(pio_ior_[p] |
                              (pio_output_[p] & u8(~pio_ior_[p]))));
            break;
    }
}

u8 Bus::pioControlRead() const {
    return u8((pio_icw_[0] & 0xc0) | (pio_icw_[1] >> 4));
}

void Bus::pioControlWrite(int p, u8 d) {
    if (pio_next_[p] == 1) {
        pio_ior_[p] = d;
        pio_next_[p] = 0;
        return;
    }
    if (pio_next_[p] == 2) {
        pio_mask_[p] = d;
        pio_next_[p] = 0;
        return;
    }

    if (!(d & 1)) {
        // Interrupt vector load.  The PIO interrupt output isn't connected to
        // Flicky's main Z80 in this machine configuration, so retaining it is
        // unnecessary for execution but accepting the command is important.
        return;
    }

    switch (d & 0x0f) {
        case 0x0f: { // select operating mode
            const u8 mode = u8(d >> 6);
            pio_mode_[p] = mode;
            if (mode == 0) {
                pioOutputCallback(p, pio_output_[p]);
                pioSetReady(p, true);
            } else if (mode == 3) {
                pioSetReady(p, false);
                pio_next_[p] = 1;
            }
            break;
        }
        case 0x07: // interrupt control word
            pio_icw_[p] = d;
            if (d & 0x10) pio_next_[p] = 2;
            break;
        case 0x03: // interrupt enable flip-flop
            pio_icw_[p] = u8((d & 0x80) | (pio_icw_[p] & 0x7f));
            break;
        default:
            break;
    }
}

u8 Bus::soundDataRead() {
    // This is an *external* read of the PIO port pins by the sound CPU, not a
    // Z80 register read through the PIO's data register.
    const u8 d = pioPortRead(0);
    pioStrobe(0, false);
    pioStrobe(0, true);
    return d;
}

u8 Bus::ioRead(u16 port) {
    const unsigned p = port & 0x1f;
    if (p <= 0x03) return input_ ? input_->readP1() : 0xff;
    if (p <= 0x07) return input_ ? input_->readP2() : 0xff;
    if (p <= 0x0b) return input_ ? input_->readSystem() : 0xff;
    if (p == 0x0c || p == 0x0e) return input_ ? input_->readSWA() : 0xff;
    if (p == 0x0d || p == 0x0f || (p >= 0x10 && p <= 0x13))
        return input_ ? input_->readSWB() : 0xff;
    if (p >= 0x18 && p <= 0x1b) {
        const int off = int(p - 0x18);
        return (off & 2) ? pioControlRead() : pioDataRead(off & 1);
    }
    return 0xff;
}

void Bus::ioWrite(u16 port, u8 v) {
    const unsigned p = port & 0x1f;
    if (p < 0x18 || p > 0x1b) return;
    const int off = int(p - 0x18);
    if (off & 2) pioControlWrite(off & 1, v);
    else pioDataWrite(off & 1, v);
}

void Bus::renderVideo(){if(video_dev_)video_dev_->render(video_,sprite_,palette_,mix_collision_,sprite_collision_,mix_summary_,sprite_summary_);}
void Bus::renderVideoPartialCurrent(){
    if(!video_dev_) return;
    const u64 frameCycle = current_machine_cycle_ % u64(FlickyTiming::CpuCyclesPerFrame);
    int vpos = int(frameCycle / FlickyTiming::CpuCyclesPerScanline);
    if(vpos >= FlickyVideo::NativeHeight) vpos = FlickyVideo::NativeHeight - 1;
    video_dev_->renderPartial(video_,sprite_,palette_,mix_collision_,sprite_collision_,mix_summary_,sprite_summary_,vpos);
}

SoundBus::SoundBus() : main_(0), audio_(0), sound_cpu_(0) {
    rom_.fill(0xff);
    ram_.fill(0);
}

void SoundBus::connect(Bus* m, FlickyAudio* a, Z80* soundCpu) {
    main_ = m;
    audio_ = a;
    sound_cpu_ = soundCpu;
}

void SoundBus::reset() { ram_.fill(0); psg_ready_until_.fill(0); }

void SoundBus::startPsgReadyDelay(int chip) {
    if(!sound_cpu_) return;
    // SN76489A READY remains low for 4 * internal divider clocks. The two
    // System 1 chips run at 2 MHz and 4 MHz, while the sound Z80 is 4 MHz.
    const u64 delay = chip == 0 ? 64ULL : 32ULL;
    psg_ready_until_[chip] = sound_cpu_->totalCycles() + delay;
}

bool SoundBus::installROM(const std::vector<u8>& v) {
    if (v.size() != 0x2000) return false;
    rom_.fill(0xff);
    std::copy(v.begin(), v.end(), rom_.begin());
    return true;
}

u8 SoundBus::read8(u16 a) {
    if (a < 0x8000) return rom_[a];
    if (a >= 0x8000 && a < 0xa000) return ram_[a & 0x7ff];
    if (a >= 0xe000) return main_ ? main_->soundDataRead() : 0xff;
    return 0xff;
}

void SoundBus::write8(u16 a, u8 v) {
    if (a >= 0x8000 && a < 0xa000) {
        ram_[a & 0x7ff] = v;
        return;
    }
    if (a >= 0xa000 && a < 0xc000) {
        if (audio_) {
            if (sound_cpu_) audio_->advanceToBoardCycle(sound_cpu_->totalCycles());
            audio_->writeSN1(v);
        }
        startPsgReadyDelay(0);
        return;
    }
    if (a >= 0xc000 && a < 0xe000) {
        if (audio_) {
            if (sound_cpu_) audio_->advanceToBoardCycle(sound_cpu_->totalCycles());
            audio_->writeSN2(v);
        }
        startPsgReadyDelay(1);
    }
}
} // namespace board_flicky
