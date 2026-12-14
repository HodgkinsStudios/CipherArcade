#include "Bus.h"
#include "../input/DonkeyKongInput.h"
#include "../audio/DonkeyKongAudio.h"
#include "Timing.h"
namespace board_donkeykong {
namespace {
const u8 DMA_ROTATING_PRIORITY = 0x10;
const u8 DMA_EXTENDED_WRITE    = 0x20;
const u8 DMA_TC_STOP           = 0x40;
const u8 DMA_AUTOLOAD          = 0x80;
}

Bus::Bus() : rom_(0), input_(0), audio_(0) { reset(); }
void Bus::connect(const EmbeddedDonkeyKongRomSet* rom, DonkeyKongInput* input, DonkeyKongAudio* audio) {
    rom_=rom; input_=input; audio_=audio;
}
void Bus::reset() {
    work_ram_.fill(0); sprite_ram_.fill(0); video_ram_.fill(0);
    for (std::size_t i=0;i<dma_channels_.size();++i) dma_channels_[i]=DmaChannel();
    dma_transfer_mode_=0; dma_status_=0; dma_request_=0; dma_latch_=0; dma_temp_=0;
    dma_msb_=false; dma_hrq_=false; dma_hlda_=false; dma_tc_=false;
    dma_state_=DmaSI; dma_current_channel_=-1; dma_last_channel_=3;
    dma_hold_cycles_=0; dma_transfers_=0;
    watchdog_clocks_=0; watchdog_resets_=0; watchdog_fired_=false;
    nmi_enabled_=false; flip_screen_=false; sprite_bank_=0; palette_bank_=0;
}

void Bus::resetFromWatchdog() {
    const std::array<u8,0x0c00> work=work_ram_;
    const std::array<u8,0x400> sprite=sprite_ram_;
    const std::array<u8,0x400> video=video_ram_;
    const u64 hold=dma_hold_cycles_;
    const u64 transfers=dma_transfers_;
    const u64 retriggers=watchdog_resets_;
    reset();
    work_ram_=work;
    sprite_ram_=sprite;
    video_ram_=video;
    // These are emulator diagnostics, not chip registers; keep them cumulative.
    dma_hold_cycles_=hold;
    dma_transfers_=transfers;
    watchdog_resets_=retriggers;
}

u8 Bus::read8(u16 a) {
    if (a<=0x4fff) return rom_ ? rom_->main[static_cast<std::size_t>(a)] : 0xff;
    if (a>=0x6000 && a<=0x6bff) return work_ram_[a-0x6000];
    if (a>=0x7000 && a<=0x73ff) return sprite_ram_[a-0x7000];
    if (a>=0x7400 && a<=0x77ff) return video_ram_[a-0x7400];
    if (a>=0x7800 && a<=0x780f) return readDmaRegister(a-0x7800);
    if (a==0x7c00) return input_?input_->readIN0():0;
    if (a==0x7c80) return input_?input_->readIN1():0;
    if (a==0x7d00) {
        // On the TKG-04 two-board set the IN2 read strobe also retriggers the
        // hardware watchdog and clocks the physical coin bookkeeping input.
        watchdog_clocks_=0;
        ++watchdog_resets_;
        u8 value=input_?input_->readIN2():0;
        if (audio_ && audio_->mainStatusBit()) value|=0x40;
        else value&=static_cast<u8>(~0x40);
        return value;
    }
    if (a==0x7d80) return input_?input_->readDSW():0x80;
    return 0xff;
}

void Bus::write8(u16 a,u8 v) {
    if (a>=0x6000 && a<=0x6bff) { work_ram_[a-0x6000]=v; return; }
    if (a>=0x7000 && a<=0x73ff) { sprite_ram_[a-0x7000]=v; return; }
    if (a>=0x7400 && a<=0x77ff) { video_ram_[a-0x7400]=v; return; }
    if (a>=0x7800 && a<=0x780f) { writeDmaRegister(a-0x7800,v); return; }
    if (a==0x7c00) { if(audio_) audio_->setSoundCommand(v); return; }
    if (a>=0x7d00 && a<=0x7d07) { if(audio_) audio_->setTrigger(a-0x7d00,(v&1)!=0); return; }
    if (a==0x7d80) { if(audio_) audio_->setIrqLine(v!=0); return; }
    if (a==0x7d82) { flip_screen_=(v&1)!=0; return; }
    if (a==0x7d83) { sprite_bank_=v&1; return; }
    if (a==0x7d84) { nmi_enabled_=(v&1)!=0; return; }
    if (a==0x7d85) {
        // The DK PCB ties this latch to DREQ0 and DREQ1.  Do not copy sprite
        // RAM here: the real 8257 arbitrates for the Z80 bus and alternates
        // channels 0/1 through an external byte latch.
        if (v&1) dma_request_|=0x03;
        else dma_request_&=static_cast<u8>(~0x03);
        return;
    }
    if (a==0x7d86) { palette_bank_=(palette_bank_&2)|(v&1); return; }
    if (a==0x7d87) { palette_bank_=(palette_bank_&1)|((v&1)<<1); return; }
}

u8 Bus::ioRead(u16) { return 0xff; }
void Bus::ioWrite(u16,u8) {}

u8 Bus::readDmaRegister(int reg) {
    reg&=0x0f;
    if (reg>=0 && reg<=7) {
        const int ch=reg>>1;
        const bool count=(reg&1)!=0;
        u8 value=0xff;
        if (!dma_msb_) {
            value=static_cast<u8>((count?dma_channels_[ch].count:dma_channels_[ch].address)&0xff);
        } else if (!count) {
            value=static_cast<u8>(dma_channels_[ch].address>>8);
        } else {
            value=static_cast<u8>((dma_channels_[ch].count>>8)&0x3f);
            // This board uses the 8257's reversed read/write convention.
            // Convert our internal direction back to the externally visible bits.
            u8 mode=dma_channels_[ch].mode;
            if (mode) mode=(mode==DmaWrite)?DmaRead:DmaWrite;
            value|=static_cast<u8>((mode&3)<<6);
        }
        dma_msb_=!dma_msb_;
        return value;
    }
    if (reg==8) {
        const u8 value=dma_status_;
        dma_status_&=0xf0; // reading status clears the four terminal-count flags
        return value;
    }
    return 0xff;
}

void Bus::writeDmaRegister(int reg,u8 v) {
    reg&=0x0f;
    if (reg>=0 && reg<=7) {
        const int ch=reg>>1;
        const bool count=(reg&1)!=0;
        DmaChannel& c=dma_channels_[static_cast<std::size_t>(ch)];
        if (!dma_msb_) {
            if (count) c.count=static_cast<u16>((c.count&0x3f00)|v);
            else c.address=static_cast<u16>((c.address&0xff00)|v);
        } else if (!count) {
            c.address=static_cast<u16>((c.address&0x00ff)|(static_cast<u16>(v)<<8));
        } else {
            c.count=static_cast<u16>((c.count&0x00ff)|(static_cast<u16>(v&0x3f)<<8));
            u8 mode=static_cast<u8>((v>>6)&3);
            // Nintendo wires the 8257 with reverse R/W mode: externally encoded
            // WRITE means memory->I/O and READ means I/O->memory.
            if (mode) mode=(mode==1)?DmaRead:DmaWrite;
            c.mode=mode;
        }
        // With autoload active, writes to channel 2 are mirrored byte-for-byte
        // into channel 3, exactly as the 8257 reload registers behave.  Do not
        // copy the whole structure: partially programmed registers must retain
        // their untouched byte in channel 3.
        if ((dma_transfer_mode_&DMA_AUTOLOAD) && ch==2) {
            DmaChannel& reload=dma_channels_[3];
            if (!dma_msb_) {
                if (count) reload.count=static_cast<u16>((reload.count&0x3f00)|v);
                else reload.address=static_cast<u16>((reload.address&0xff00)|v);
            } else if (!count) {
                reload.address=static_cast<u16>((reload.address&0x00ff)|(static_cast<u16>(v)<<8));
            } else {
                reload.count=static_cast<u16>((reload.count&0x00ff)|(static_cast<u16>(v&0x3f)<<8));
                reload.mode=c.mode;
            }
        }
        dma_msb_=!dma_msb_;
        return;
    }
    if (reg==8) {
        dma_transfer_mode_=v;
        return;
    }
}

bool Bus::selectNextDmaChannel() {
    int priority[4]={0,1,2,3};
    if (dma_transfer_mode_&DMA_ROTATING_PRIORITY) {
        int last=dma_last_channel_;
        for (int ch=3;ch>=0;--ch) {
            priority[ch]=last;
            if (--last<0) last=3;
        }
    }
    for (int p=0;p<4;++p) {
        const int ch=priority[p];
        const u8 mask=static_cast<u8>(1u<<ch);
        if ((dma_request_&mask) && (dma_transfer_mode_&mask)) {
            dma_current_channel_=ch;
            dma_last_channel_=ch;
            return true;
        }
    }
    dma_current_channel_=-1;
    return false;
}

u8 Bus::dmaIoRead(int channel) const {
    // DK uses channel 1's IOR pin to read the board's external DMA latch.
    return channel==1 ? dma_latch_ : 0xff;
}
void Bus::dmaIoWrite(int channel,u8 value) {
    // DK uses channel 0's IOW pin to load the external DMA latch.
    if (channel==0) dma_latch_=value;
}

void Bus::dmaReadPhase() {
    if (dma_current_channel_<0) return;
    const DmaChannel& c=dma_channels_[static_cast<std::size_t>(dma_current_channel_)];
    switch (c.mode) {
        case DmaWrite: dma_temp_=dmaIoRead(dma_current_channel_); break; // I/O -> memory
        case DmaRead:  dma_temp_=readMappedForDma(c.address); break;    // memory -> I/O
        default: break;
    }
}
void Bus::dmaWritePhase() {
    if (dma_current_channel_<0) return;
    const DmaChannel& c=dma_channels_[static_cast<std::size_t>(dma_current_channel_)];
    switch (c.mode) {
        case DmaWrite: writeMappedForDma(c.address,dma_temp_); break;
        case DmaRead:  dmaIoWrite(dma_current_channel_,dma_temp_); break;
        default: break;
    }
}

void Bus::advanceDmaChannel() {
    if (dma_current_channel_<0) return;
    const int ch=dma_current_channel_;
    DmaChannel& c=dma_channels_[static_cast<std::size_t>(ch)];
    const u8 mask=static_cast<u8>(1u<<ch);

    bool autoloadReload=false;
    if (dma_tc_) {
        dma_status_|=mask;
        if ((dma_transfer_mode_&DMA_AUTOLOAD) && ch==2) {
            c=dma_channels_[3];
            autoloadReload=true;
        } else if (dma_transfer_mode_&DMA_TC_STOP) {
            dma_transfer_mode_&=static_cast<u8>(~mask);
        }
    }
    if (!autoloadReload) {
        c.address=static_cast<u16>(c.address+1);
        c.count=static_cast<u16>((c.count-1)&0x3fff);
    }
    ++dma_transfers_;
}

void Bus::clockDmaOneCycle() {
    switch (dma_state_) {
        case DmaSI:
            dma_tc_=false;
            if (selectNextDmaChannel()) dma_state_=DmaS0;
            break;
        case DmaS0:
            dma_hrq_=true;
            if (dma_hlda_) dma_state_=DmaS1;
            break;
        case DmaS1:
            dma_tc_=false;
            dma_state_=DmaS2;
            break;
        case DmaS2:
            dma_state_=DmaS3;
            break;
        case DmaS3: {
            dmaReadPhase();
            if (dma_transfer_mode_&DMA_EXTENDED_WRITE) dmaWritePhase();
            const DmaChannel& c=dma_channels_[static_cast<std::size_t>(dma_current_channel_)];
            if (c.count==0 && c.mode!=DmaRead) dma_tc_=true;
            dma_state_=DmaS4; // READY is tied active on the DK board path.
            break;
        }
        case DmaSW:
            // READY wait state (not reached with READY asserted).
            dma_state_=DmaS4;
            break;
        case DmaS4: {
            if (!(dma_transfer_mode_&DMA_EXTENDED_WRITE)) dmaWritePhase();
            const DmaChannel& c=dma_channels_[static_cast<std::size_t>(dma_current_channel_)];
            if (c.count==0 && c.mode==DmaRead) dma_tc_=true;
            advanceDmaChannel();
            if (dma_hlda_ && selectNextDmaChannel()) dma_state_=DmaS1;
            else {
                dma_hrq_=false;
                dma_current_channel_=-1;
                dma_state_=DmaSI;
            }
            break;
        }
    }
}

void Bus::clockDmaWhileCpuRuns(int cycles) {
    // Before HRQ is acknowledged the controller's SI/S0 arbitration logic still
    // advances. Once HRQ is up, the CPU owns time until it acknowledges BUSREQ.
    for (int i=0;i<cycles && !dma_hrq_;++i) clockDmaOneCycle();
}
void Bus::clockDmaHeldCycle() {
    ++dma_hold_cycles_;
    clockDmaOneCycle();
}

u8 Bus::readMappedForDma(u16 a) const {
    if (a<=0x4fff) return rom_?rom_->main[static_cast<std::size_t>(a)]:0xff;
    if (a>=0x6000&&a<=0x6bff) return work_ram_[a-0x6000];
    if (a>=0x7000&&a<=0x73ff) return sprite_ram_[a-0x7000];
    if (a>=0x7400&&a<=0x77ff) return video_ram_[a-0x7400];
    return 0xff;
}
void Bus::writeMappedForDma(u16 a,u8 v) {
    if (a>=0x6000&&a<=0x6bff) work_ram_[a-0x6000]=v;
    else if (a>=0x7000&&a<=0x73ff) sprite_ram_[a-0x7000]=v;
    else if (a>=0x7400&&a<=0x77ff) video_ram_[a-0x7400]=v;
}

void Bus::clockWatchdog(int cpuClocks) {
    if (cpuClocks<=0 || watchdog_fired_) return;
    watchdog_clocks_+=static_cast<u64>(cpuClocks);
    const u64 timeout=DonkeyKongTiming::CpuClockHz*3ULL;
    if (watchdog_clocks_>=timeout) watchdog_fired_=true;
}
} // namespace board_donkeykong
