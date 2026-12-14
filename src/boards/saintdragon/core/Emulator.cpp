#include "Emulator.h"
#include "Timing.h"
#include <algorithm>
#include <cstring>
namespace board_saintdragon {
Emulator* Emulator::active_=nullptr;
Emulator::Emulator(){active_=this;} Emulator::~Emulator(){if(active_==this)active_=nullptr;}
u16 Emulator::get16(const std::vector<u8>&v,u32 a){return static_cast<u16>((static_cast<u16>(v[a])<<8)|v[a+1]);}u16 Emulator::get16a(const std::array<u8,0x10000>&v,u32 a){a&=0xffff;return static_cast<u16>((v[a]<<8)|v[(a+1)&0xffff]);}void Emulator::put16(std::array<u8,0x10000>&v,u32 a,u16 x){a&=0xffff;v[a]=x>>8;v[(a+1)&0xffff]=x&255;}
u16 Emulator::bitswap(u16 x,const int p[16]){u16 y=0;for(int i=0;i<16;++i)y|=((x>>p[i])&1u)<<(15-i);return y;}
void Emulator::decryptD65006(){static const int p0[16]={13,14,15,0,1,8,9,10,11,12,5,6,7,2,3,4},p1[16]={15,13,11,9,7,5,3,1,14,12,10,8,6,4,2,0},p2[16]={0,1,2,3,4,5,6,7,11,10,9,8,15,14,13,12};for(u32 i=0;i<0x40000/2;++i){u16 x=get16(rom_.maincpu,i*2),y;bool special=((i|(0x248/2))==i);if(i<0x8000/2)y=bitswap(x,special?p1:p0);else if(i<0x10000/2)y=bitswap(x,p2);else if(i<0x18000/2)y=bitswap(x,special?p1:p0);else if(i<0x20000/2)y=bitswap(x,p1);else y=bitswap(x,p2);rom_.maincpu[i*2]=y>>8;rom_.maincpu[i*2+1]=y&255;}}
bool Emulator::loadEmbeddedRomSet(std::string&e){SaintDragonRomSet r;if(!loadEmbeddedSaintDragonROM(r,e))return false;rom_=std::move(r);decryptD65006();video_.setGraphics(rom_.scroll1,rom_.scroll2,rom_.scroll3,rom_.sprites,rom_.priorityProm);audio_.setRoms(&rom_.oki1,&rom_.oki2);gate_hs_.fill(0);loaded_=true;reset();return true;}
void Emulator::reset(){main_ram_.fill(0);sound_ram_.fill(0);gate_active_=false;ym_irq_state_=false;sound_to_main_=main_to_sound_=0;frames_=0;sound_cycle_frac_=0;sound_slice_active_=false;sound_slice_start_run_=sound_slice_budget_=sound_slice_audio_done_=0;current_scanline_=-1;current_scanline_rendered_=false;video_.reset();audio_.reset();input_.reset();m68k_init(&main_cpu_,nullptr,0);m68k_init(&sound_cpu_,nullptr,0);m68k_set_read8_callback(&main_cpu_,mainRead8cb);m68k_set_read16_callback(&main_cpu_,mainRead16cb);m68k_set_read32_callback(&main_cpu_,mainRead32cb);m68k_set_write8_callback(&main_cpu_,mainWrite8cb);m68k_set_write16_callback(&main_cpu_,mainWrite16cb);m68k_set_write32_callback(&main_cpu_,mainWrite32cb);m68k_set_read8_callback(&sound_cpu_,soundRead8cb);m68k_set_read16_callback(&sound_cpu_,soundRead16cb);m68k_set_read32_callback(&sound_cpu_,soundRead32cb);m68k_set_write8_callback(&sound_cpu_,soundWrite8cb);m68k_set_write16_callback(&sound_cpu_,soundWrite16cb);m68k_set_write32_callback(&sound_cpu_,soundWrite32cb);if(loaded_){m68k_reset(&main_cpu_);m68k_reset(&sound_cpu_);}}
u16 Emulator::protectedRomRead(u32 a)const{a&=0xfffff;if(a<0x40000&&gate_active_&&((gate_hs_[4]<<6)&0x3ffc0)==(a&0x3ffc0))return 0x835d;return get16(rom_.maincpu,a&~1u);}
void Emulator::protectedRomWrite(u32 a,u16 v,u16 mask){if(a<0x20000||a>0x2ffff)return;int o=(a>>1)&7;gate_hs_[o]=static_cast<u16>((gate_hs_[o]&~mask)|(v&mask));gate_active_=(o==4&&gate_hs_[0]==0x0000&&gate_hs_[1]==0x0055&&gate_hs_[2]==0x00aa&&gate_hs_[3]==0x00ff);}
void Emulator::writeActiveLayers(u16 value,u16 mask){
    // MAME's Mega System 1 handler COMBINEs the new layer register first and
    // then update_partial(vpos()). Therefore the current scanline sees the
    // newly written value; later writes on the same line only affect future
    // scanlines because that line has already been rendered.
    video_.setActiveLayers(value,mask);
    if(current_scanline_>=0&&!current_scanline_rendered_){
        video_.renderScanline(current_scanline_);
        current_scanline_rendered_=true;
    }
}
void Emulator::writeScreenFlag(u16 value,u16 mask){
    const bool oldReset=(video_.screenFlag()&0x10)!=0;
    video_.setScreenFlag(value,mask);
    const bool newReset=(video_.screenFlag()&0x10)!=0;

    // The board drives the sound 68000 reset line directly from bit 4. Keep
    // the CPU held by the scheduler while asserted, and initialize it exactly
    // once when reset is first asserted.
    if(!oldReset&&newReset)m68k_reset(&sound_cpu_);

    // MAME resets both M6295s on every screen-control write while bit 4 is
    // high. Reset YM on both edges in this standalone core: the assert edge
    // guarantees silent held-reset output, and the release edge reproduces
    // YM2151's active-low reset release state before the sound CPU resumes.
    if(newReset){
        if(!oldReset){audio_.resetYm();ym_irq_state_=false;}
        audio_.resetOkis();
    }else if(oldReset){
        audio_.resetYm();
        ym_irq_state_=false;
    }
}
u16 Emulator::mainRead16(u32 a){
    a&=0xfffff;a&=~1u;
    if(a<0x80000)return protectedRomRead(a);
    // Work RAM is by far the hottest non-ROM range; keep it ahead of the
    // comparatively rare I/O/video checks in the callback path.
    if(a>=0x0f0000)return get16a(main_ram_,a-0x0f0000);
    if(a==0x080000)return input_.systemPort();
    if(a==0x080002)return input_.p1Port();
    if(a==0x080004)return input_.p2Port();
    if(a==0x080006)return input_.dswPort();
    if(a==0x080008)return sound_to_main_;
    if(a>=0x084008&&a<=0x08400c)return video_.scrollRegRead(2,(a-0x084008)/2);
    if(a==0x084100)return video_.spriteFlag();
    if(a>=0x084200&&a<=0x084204)return video_.scrollRegRead(0,(a-0x084200)/2);
    if(a>=0x084208&&a<=0x08420c)return video_.scrollRegRead(1,(a-0x084208)/2);
    if(a>=0x088000&&a<=0x0887fe)return video_.paletteRead((a-0x088000)/2);
    if(a>=0x08c000&&a<=0x08ffff)return video_.objectRead(((a-0x08c000)&0x1fff)/2);
    if(a>=0x090000&&a<=0x093ffe)return video_.scrollRead(0,(a-0x090000)/2);
    if(a>=0x094000&&a<=0x097ffe)return video_.scrollRead(1,(a-0x094000)/2);
    if(a>=0x098000&&a<=0x09bffe)return video_.scrollRead(2,(a-0x098000)/2);
    return 0xffff;
}
u8 Emulator::mainRead8(u32 a){
    a&=0xfffff;
    if(a>=0x0f0000)return main_ram_[a-0x0f0000];
    const u16 w=mainRead16(a&~1u);
    return (a&1)?static_cast<u8>(w):static_cast<u8>(w>>8);
}
u32 Emulator::mainRead32(u32 a){
    a&=0xfffff;
    if(a>=0x0f0000&&a<=0x0ffffc){
        const u32 o=a-0x0f0000;
        return (static_cast<u32>(main_ram_[o])<<24)|(static_cast<u32>(main_ram_[o+1])<<16)|
               (static_cast<u32>(main_ram_[o+2])<<8)|main_ram_[o+3];
    }
    const u32 hi=mainRead16(a),lo=mainRead16(a+2);
    return (hi<<16)|lo;
}

void Emulator::mainWrite16(u32 a,u16 v){
    a&=0xfffff;a&=~1u;
    if(a>=0x20000&&a<=0x2ffff){protectedRomWrite(a,v,0xffff);return;}
    if(a>=0x0f0000){put16(main_ram_,a-0x0f0000,v);return;}
    if(a==0x084000){writeActiveLayers(v);return;}
    if(a>=0x084008&&a<=0x08400c){video_.scrollRegWrite(2,(a-0x084008)/2,v);return;}
    if(a==0x084100){video_.setSpriteFlag(v);return;}
    if(a>=0x084200&&a<=0x084204){video_.scrollRegWrite(0,(a-0x084200)/2,v);return;}
    if(a>=0x084208&&a<=0x08420c){video_.scrollRegWrite(1,(a-0x084208)/2,v);return;}
    if(a==0x084300){writeScreenFlag(v);return;}
    if(a==0x084308){main_to_sound_=v;m68k_set_irq(&sound_cpu_,4);return;}
    if(a>=0x088000&&a<=0x0887fe){video_.paletteWrite((a-0x088000)/2,v);return;}
    if(a>=0x08c000&&a<=0x08ffff){video_.objectWrite(((a-0x08c000)&0x1fff)/2,v);return;}
    if(a>=0x090000&&a<=0x093ffe){video_.scrollWrite(0,(a-0x090000)/2,v);return;}
    if(a>=0x094000&&a<=0x097ffe){video_.scrollWrite(1,(a-0x094000)/2,v);return;}
    if(a>=0x098000&&a<=0x09bffe){video_.scrollWrite(2,(a-0x098000)/2,v);return;}
}

void Emulator::mainWrite8(u32 a,u8 v){
    a&=0xfffff;
    const u32 e=a&~1u;const u16 val=(a&1)?v:static_cast<u16>(v<<8),mask=(a&1)?0x00ff:0xff00;
    if(e>=0x20000&&e<=0x2ffff){protectedRomWrite(e,val,mask);return;}
    // Mega System 1 work-RAM byte writes mirror the byte into both halves of
    // the 16-bit word; several games depend on this bus quirk.
    if(e>=0x0f0000){const u32 o=(e-0x0f0000)&0xffff;main_ram_[o]=v;main_ram_[(o+1)&0xffff]=v;return;}
    if(e==0x084000){writeActiveLayers(val,mask);return;}
    if(e>=0x084008&&e<=0x08400c){video_.scrollRegWrite(2,(e-0x084008)/2,val,mask);return;}
    if(e==0x084100){video_.setSpriteFlag(val,mask);return;}
    if(e>=0x084200&&e<=0x084204){video_.scrollRegWrite(0,(e-0x084200)/2,val,mask);return;}
    if(e>=0x084208&&e<=0x08420c){video_.scrollRegWrite(1,(e-0x084208)/2,val,mask);return;}
    if(e==0x084300){writeScreenFlag(val,mask);return;}
    if(e==0x084308){main_to_sound_=static_cast<u16>((main_to_sound_&~mask)|(val&mask));m68k_set_irq(&sound_cpu_,4);return;}
    const u16 old=mainRead16(e);mainWrite16(e,static_cast<u16>((old&~mask)|(val&mask)));
}


void Emulator::mainWrite32(u32 a,u32 v){
    a&=0xfffff;
    if(a>=0x0f0000&&a<=0x0ffffc){
        const u32 o=a-0x0f0000;
        main_ram_[o]=static_cast<u8>(v>>24);main_ram_[o+1]=static_cast<u8>(v>>16);
        main_ram_[o+2]=static_cast<u8>(v>>8);main_ram_[o+3]=static_cast<u8>(v);
        return;
    }
    mainWrite16(a,static_cast<u16>(v>>16));
    mainWrite16(a+2,static_cast<u16>(v));
}


void Emulator::updateYmIrq(){
    const bool irq=audio_.ymIrq();
    // MAME receives a YM2151 line callback and issues HOLD_LINE only when the
    // output asserts.  Do the same here: one IRQ4 per low->high transition,
    // not one IRQ per scheduler slice while the timer output stays high.
    if(irq&&!ym_irq_state_)m68k_set_irq(&sound_cpu_,4);
    ym_irq_state_=irq;
}
void Emulator::advanceSoundAudio(int cycles){
    if(cycles<=0)return;
    audio_.advanceSoundCycles(cycles);
    updateYmIrq();
}
void Emulator::syncSoundAudioForIo(){
    if(!sound_slice_active_)return;
    int elapsed=m68k_cycles_run(&sound_cpu_)-sound_slice_start_run_;
    if(elapsed<0)elapsed=0;
    if(elapsed>sound_slice_budget_)elapsed=sound_slice_budget_;
    const int delta=elapsed-sound_slice_audio_done_;
    if(delta>0){
        advanceSoundAudio(delta);
        sound_slice_audio_done_+=delta;
    }
}
u16 Emulator::soundRead16(u32 a){
    a&=0xfffff;a&=~1u;
    if(a<0x20000)return get16(rom_.audiocpu,a);
    if(a>=0x0e0000)return get16a(sound_ram_,a&0xffff);
    if(a==0x040000)return main_to_sound_;
    if((a>=0x080000&&a<=0x080002)||a==0x0a0000||a==0x0c0000)syncSoundAudioForIo();
    // The YM2151 is connected only to D0-D7.  Port 0 readback is 0xff;
    // port 1 is status, while the unmapped high byte remains 0xff.
    if(a==0x080000)return 0xffff;
    if(a==0x080002)return static_cast<u16>(0xff00u|audio_.ymStatus());
    // Saint Dragon uses the Mega System 1 OKI-status protection behavior:
    // the actual status byte at the first low-byte address reads as zero.
    if(a==0x0a0000||a==0x0c0000)return 0xff00;
    return 0xffff;
}
u8 Emulator::soundRead8(u32 a){
    a&=0xfffff;
    if(a<0x20000)return rom_.audiocpu[a];
    if(a>=0x0e0000)return sound_ram_[a&0xffff];
    if(a==0x0a0001||a==0x0c0001){syncSoundAudioForIo();return 0;}
    const u16 w=soundRead16(a&~1u);return(a&1)?static_cast<u8>(w):static_cast<u8>(w>>8);
}
u32 Emulator::soundRead32(u32 a){
    a&=0xfffff;
    if(a<0x1fffd){
        return (static_cast<u32>(rom_.audiocpu[a])<<24)|(static_cast<u32>(rom_.audiocpu[a+1])<<16)|
               (static_cast<u32>(rom_.audiocpu[a+2])<<8)|rom_.audiocpu[a+3];
    }
    if(a>=0x0e0000){
        const u32 o=a&0xffff;
        if(o<=0xfffc)return (static_cast<u32>(sound_ram_[o])<<24)|(static_cast<u32>(sound_ram_[o+1])<<16)|
                             (static_cast<u32>(sound_ram_[o+2])<<8)|sound_ram_[o+3];
    }
    const u32 hi=soundRead16(a),lo=soundRead16(a+2);
    return (hi<<16)|lo;
}
void Emulator::soundWrite16(u32 a,u16 v){
    a&=0xfffff;a&=~1u;
    if(a>=0x0e0000){put16(sound_ram_,a&0xffff,v);return;}
    if(a==0x060000){sound_to_main_=v;return;}
    if(a>=0x080000&&a<=0x0c0002)syncSoundAudioForIo();
    if(a==0x080000){audio_.ymWriteAddress(v&255);return;}
    if(a==0x080002){audio_.ymWriteData(v&255);return;}
    if(a>=0x0a0000&&a<=0x0a0002){audio_.okiWrite(0,v&255);return;}
    if(a>=0x0c0000&&a<=0x0c0002){audio_.okiWrite(1,v&255);return;}
}
void Emulator::soundWrite8(u32 a,u8 v){
    a&=0xfffff;const u32 e=a&~1u;
    if(e>=0x0e0000){sound_ram_[a&0xffff]=v;return;}
    if(e>=0x080000&&e<=0x0c0002)syncSoundAudioForIo();
    if(e==0x080000){if(a&1)audio_.ymWriteAddress(v);return;}
    if(e==0x080002){if(a&1)audio_.ymWriteData(v);return;}
    // The OKI ranges are .umask16(0x00ff).cswidth(16) on Mega System 1.
    // The 16-bit chip-select width smears 8-bit writes across the bus, so a
    // command written on either byte lane reaches the low-byte OKI input.
    if(e>=0x0a0000&&e<=0x0a0002){audio_.okiWrite(0,v);return;}
    if(e>=0x0c0000&&e<=0x0c0002){audio_.okiWrite(1,v);return;}
    if(e==0x060000){u16 old=sound_to_main_;sound_to_main_=(a&1)?static_cast<u16>((old&0xff00)|v):static_cast<u16>((old&0x00ff)|(v<<8));return;}
}
void Emulator::soundWrite32(u32 a,u32 v){
    a&=0xfffff;
    if(a>=0x0e0000){
        const u32 o=a&0xffff;
        if(o<=0xfffc){sound_ram_[o]=static_cast<u8>(v>>24);sound_ram_[o+1]=static_cast<u8>(v>>16);sound_ram_[o+2]=static_cast<u8>(v>>8);sound_ram_[o+3]=static_cast<u8>(v);return;}
    }
    soundWrite16(a,static_cast<u16>(v>>16));
    soundWrite16(a+2,static_cast<u16>(v));
}

u8 Emulator::mainRead8cb(M68kCpu*,u32 a){return active_->mainRead8(a);}u16 Emulator::mainRead16cb(M68kCpu*,u32 a){return active_->mainRead16(a);}u32 Emulator::mainRead32cb(M68kCpu*,u32 a){return active_->mainRead32(a);}void Emulator::mainWrite8cb(M68kCpu*,u32 a,u8 v){active_->mainWrite8(a,v);}void Emulator::mainWrite16cb(M68kCpu*,u32 a,u16 v){active_->mainWrite16(a,v);}void Emulator::mainWrite32cb(M68kCpu*,u32 a,u32 v){active_->mainWrite32(a,v);}u8 Emulator::soundRead8cb(M68kCpu*,u32 a){return active_->soundRead8(a);}u16 Emulator::soundRead16cb(M68kCpu*,u32 a){return active_->soundRead16(a);}u32 Emulator::soundRead32cb(M68kCpu*,u32 a){return active_->soundRead32(a);}void Emulator::soundWrite8cb(M68kCpu*,u32 a,u8 v){active_->soundWrite8(a,v);}void Emulator::soundWrite16cb(M68kCpu*,u32 a,u16 v){active_->soundWrite16(a,v);}void Emulator::soundWrite32cb(M68kCpu*,u32 a,u32 v){active_->soundWrite32(a,v);}
void Emulator::runFrame(){
    if(!loaded_)return;
    for(int line=0;line<SaintDragonTiming::VerticalTotal;++line){
        current_scanline_=line;current_scanline_rendered_=false;
        if(line==SaintDragonTiming::RteIrqScanline)m68k_set_irq(&main_cpu_,3);
        if(line==SaintDragonTiming::RasterIrqScanline)m68k_set_irq(&main_cpu_,1);
        if(line==SaintDragonTiming::VblankIrqScanline){m68k_set_irq(&main_cpu_,2);video_.vblankBuffer(main_ram_.data(),main_ram_.size());}

        sound_cycle_frac_+=static_cast<u64>(SaintDragonTiming::SoundClockHz)*SaintDragonTiming::HorizontalTotal;
        const int soundTotal=static_cast<int>(sound_cycle_frac_/SaintDragonTiming::MainClockHz);
        sound_cycle_frac_%=SaintDragonTiming::MainClockHz;

        // Exact result of the former remainder/division splitter. The 406
        // main cycles are always 50,50,51,51,51,51,51,51. At the 7:6 clock
        // ratio a scanline has either 473 or 474 sound cycles, with the two
        // exact slice patterns below. Precomputing them removes thousands of
        // integer divisions per frame without changing a single timeslice.
        static const int mainSlices[8]={50,50,51,51,51,51,51,51};
        static const int sound473[8]={59,59,59,59,59,59,59,60};
        static const int sound474[8]={59,59,59,59,59,59,60,60};
        const int* soundSlices=(soundTotal==473)?sound473:sound474;

        // Eight slices/scanline ~=118.2 kHz synchronization, essentially the
        // 120 kHz maximum quantum used by the reference driver.
        for(int q=0;q<8;++q){
            const int mc=mainSlices[q],sc=soundSlices[q];
            m68k_execute(&main_cpu_,mc);
            if(sc>0){
                if(!(video_.screenFlag()&0x10)){
                    // CPU callbacks synchronize the sound chips to the point of
                    // each YM/OKI access. This preserves address/data write
                    // spacing instead of bunching all chip clocks after a CPU slice.
                    sound_slice_active_=true;
                    sound_slice_start_run_=m68k_cycles_run(&sound_cpu_);
                    sound_slice_budget_=sc;
                    sound_slice_audio_done_=0;
                    m68k_execute(&sound_cpu_,sc);
                    if(sound_slice_audio_done_<sc)advanceSoundAudio(sc-sound_slice_audio_done_);
                    sound_slice_active_=false;
                }else{
                    // The sound CPU is held in reset.  Keep the board audio
                    // timeline advancing; release resets YM again before CPU execution.
                    advanceSoundAudio(sc);
                }
            }
        }
        if(!current_scanline_rendered_)video_.renderScanline(line);
    }
    current_scanline_=-1;current_scanline_rendered_=false;
    ++frames_;

    // Rocket68's timeslice target is an int accumulator. The target itself is
    // bookkeeping only; preserving cycles_remaining keeps instruction
    // overshoot intact while rebasing here prevents multi-minute signed overflow.
    main_cpu_.target_cycles=0;
    sound_cpu_.target_cycles=0;
}

}
