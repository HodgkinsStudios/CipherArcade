// Created by Jacob Hodgkins
#include "Bus.h"
#include "../input/DonkeyKongInput.h"
#include "../audio/DonkeyKong3Audio.h"
#include "Timing.h"
#include <algorithm>
namespace board_donkeykong3 {

Bus::Bus():rom_(0),input_(0),audio_(0){reset();}
void Bus::connect(const EmbeddedDonkeyKong3RomSet* r,DonkeyKongInput* i,DonkeyKong3Audio* a){rom_=r;input_=i;audio_=a;}
void Bus::reset(){
    work_ram_.fill(0); sprite_ram_.fill(0); video_ram_.fill(0);
    nmi_enabled_=false; flip_screen_=false; sprite_bank_=0; palette_bank_=0; gfx_bank_=0;
    dmaReset();
}

void Bus::dmaReset(){
    wr0_=wr1_=wr2_=wr3_=wr4_=wr5_=wr6_=0;
    port_a_base_=port_b_base_=block_len_=0;
    port_a_=port_b_=byte_counter_=0;
    timing_a_=timing_b_=mask_=match_=interrupt_control_=pulse_control_=interrupt_vector_=read_mask_=0;
    dma_read_current_=dma_reset_pointer_=0;
    follow_count_=follow_index_=0; dma_state_=DmaIdle; dma_wait_clocks_=0;
    dma_ready_input_=false; dma_force_ready_=false; dma_busreq_=false; dma_busack_=false;
    dma_latch_=0; dma_status_=0; dma_phase_=0; dma_hold_main_cycles_=0; dma_transfers_=0; dma_clocks_=0;
}

u8 Bus::read8(u16 a){
    if(a<=0x5fff) return rom_?rom_->main[a]:0xff;
    if(a>=0x6000&&a<=0x6fff) return work_ram_[a-0x6000];
    if(a>=0x7000&&a<=0x73ff) return sprite_ram_[a-0x7000];
    if(a>=0x7400&&a<=0x77ff) return video_ram_[a-0x7400];
    if(a==0x7c00) return input_?input_->readIN0():0;
    if(a==0x7c80) return input_?input_->readIN1():0;
    if(a==0x7d00) return input_?input_->readDSW0():0;
    if(a==0x7d80) return input_?input_->readDSW1():0;
    if(a>=0x8000&&a<=0x9fff) return rom_?rom_->main[a]:0xff;
    return 0xff;
}

void Bus::write8(u16 a,u8 v){
    if(a>=0x6000&&a<=0x6fff){work_ram_[a-0x6000]=v;return;}
    if(a>=0x7000&&a<=0x73ff){sprite_ram_[a-0x7000]=v;return;}
    if(a>=0x7400&&a<=0x77ff){video_ram_[a-0x7400]=v;return;}
    if(a==0x7c00){if(audio_)audio_->setLatch(0,v);return;}
    if(a==0x7c80){if(audio_)audio_->setLatch(1,v);return;}
    if(a==0x7d00){if(audio_)audio_->setLatch(2,v);return;}
    if(a==0x7d80){if(audio_)audio_->setResetLine((v&1)!=0);return;}
    if(a==0x7e80){return;} // bookkeeping coin counter only; no game-visible state
    if(a==0x7e81){gfx_bank_=(~v)&1;return;} // DK3 char bank is active-low
    if(a==0x7e82){flip_screen_=(v&1)!=0;return;}
    if(a==0x7e83){sprite_bank_=v&1;return;}
    if(a==0x7e84){nmi_enabled_=(v&1)!=0;return;}
    if(a==0x7e85){dma_ready_input_=(v&1)!=0;return;}
    if(a==0x7e86){palette_bank_=(palette_bank_&2)|(v&1);return;}
    if(a==0x7e87){palette_bank_=(palette_bank_&1)|((v&1)<<1);return;}
}

u8 Bus::ioRead(u16 port){return ((port&0xff)==0)?dmaRead():0xff;}
void Bus::ioWrite(u16 port,u8 v){if((port&0xff)==0)dmaWrite(v);}

void Bus::dmaQueue(FollowReg r){if(follow_count_<(int)follow_.size())follow_[follow_count_++]=r;}
void Bus::dmaWriteFollow(FollowReg r,u8 v){
    switch(r){
        case FollowAAddrLo:port_a_base_=u16((port_a_base_&0xff00)|v);break;
        case FollowAAddrHi:port_a_base_=u16((port_a_base_&0x00ff)|(u16(v)<<8));break;
        case FollowBlockLo:block_len_=u16((block_len_&0xff00)|v);break;
        case FollowBlockHi:block_len_=u16((block_len_&0x00ff)|(u16(v)<<8));break;
        case FollowATiming:timing_a_=v;break; case FollowBTiming:timing_b_=v;break;
        case FollowBAddrLo:port_b_base_=u16((port_b_base_&0xff00)|v);break;
        case FollowBAddrHi:port_b_base_=u16((port_b_base_&0x00ff)|(u16(v)<<8));break;
        case FollowInterruptControl:interrupt_control_=v;break; case FollowPulseControl:pulse_control_=v;break;
        case FollowInterruptVector:interrupt_vector_=v;break; case FollowMask:mask_=v;break; case FollowMatch:match_=v;break;
        case FollowReadMask:read_mask_=v;dmaSetupNextRead(0);break;
    }
}

void Bus::dmaWrite(u8 v){
    if(follow_index_<follow_count_){
        const FollowReg r=follow_[follow_index_++]; dmaWriteFollow(r,v);
        if(follow_index_>=follow_count_){
            follow_count_=follow_index_=0;
            if(r==FollowInterruptControl){
                // Z8410 WR4 interrupt-control has optional pulse/vector followers.
                if(v&0x08)dmaQueue(FollowPulseControl);
                if(v&0x10)dmaQueue(FollowInterruptVector);
            }
        }
        return;
    }
    follow_count_=follow_index_=0;
    if((v&0x87)==0x00){ // WR2
        wr2_=v; if(v&0x40)dmaQueue(FollowBTiming); return;
    }
    if((v&0x87)==0x04){ // WR1
        wr1_=v; if(v&0x40)dmaQueue(FollowATiming); return;
    }
    if((v&0x80)==0){ // WR0
        wr0_=v;
        if(v&0x08) dmaQueue(FollowAAddrLo);
        if(v&0x10) dmaQueue(FollowAAddrHi);
        if(v&0x20) dmaQueue(FollowBlockLo);
        if(v&0x40) dmaQueue(FollowBlockHi);
        return;
    }
    if((v&0x83)==0x80){ // WR3
        wr3_=v; if(v&0x08)dmaQueue(FollowMask); if(v&0x10)dmaQueue(FollowMatch); if(v&0x40)dmaEnable(); return;
    }
    if((v&0x83)==0x81){ // WR4
        wr4_=v; if(v&0x04)dmaQueue(FollowBAddrLo); if(v&0x08)dmaQueue(FollowBAddrHi); if(v&0x10)dmaQueue(FollowInterruptControl); return;
    }
    if((v&0xc7)==0x82){wr5_=v;return;} // WR5
    if((v&0x83)==0x83){ // WR6 command
        wr6_=v;
        switch(v){
            case 0xc3:
                // Z8410 RESET is a six-write sequence.  Each C3 clears one
                // sub-register column across WR0..WR6; after six writes the
                // pointer wraps.  This mirrors the device behavior used by
                // current DK3 reference emulation without disturbing the
                // game's normal continuous-transfer program.
                dmaDisable(); dma_force_ready_=false; dmaResetRegisterColumn(); dma_status_=0x38; break;
            case 0xc7: timing_a_=0; break;
            case 0xcb: timing_b_=0; break;
            case 0xcf: dmaLoad(); break;
            case 0xd3: byte_counter_=0; dma_status_|=0x30; break;
            case 0xa3: wr3_&=~0x20; dma_force_ready_=false; dma_status_|=0x08; break;
            case 0xbf: read_mask_=1; dma_read_current_=0; break;
            case 0x8b: dma_status_|=0x30; break;
            case 0xb3: dma_force_ready_=true; break;
            case 0x87: dmaEnable(); break;
            case 0x83: dmaDisable(); break;
            case 0xbb: dmaQueue(FollowReadMask); break;
            case 0xa7: dmaSetupNextRead(0); break;
            case 0xab: wr3_|=0x20; break;
            case 0xaf: wr3_&=~0x20; break;
            default: break; // unused by original DK3 program
        }
    }
}

void Bus::dmaSetupNextRead(int rr){
    if(!read_mask_)return;
    rr&=7;
    for(int i=0;i<8;i++){
        if(read_mask_&(1u<<rr)){dma_read_current_=u8(rr);return;}
        rr=(rr+1)&7;
    }
}

u8 Bus::dmaRead(){
    u8 result=0;
    switch(dma_read_current_){
        case 0: result=dma_status_; break;
        case 1: result=u8(byte_counter_); break;
        case 2: result=u8(byte_counter_>>8); break;
        case 3: result=u8(port_a_); break;
        case 4: result=u8(port_a_>>8); break;
        case 5: result=u8(port_b_); break;
        case 6: result=u8(port_b_>>8); break;
        default: result=0; break;
    }
    // When more than one read-mask bit is selected the Z8410 rotates through
    // the requested read registers.  A single selected register stays put.
    if(read_mask_ && (read_mask_&(read_mask_-1)))dmaSetupNextRead((dma_read_current_+1)&7);
    return result;
}

void Bus::dmaResetRegisterColumn(){
    switch(dma_reset_pointer_){
        case 0: wr0_=wr1_=wr2_=wr3_=wr4_=wr5_=wr6_=0; break;
        case 1:
            port_a_base_&=0xff00; timing_a_=0; timing_b_=0; mask_=0;
            port_b_base_&=0xff00; read_mask_=0; break;
        case 2:
            port_a_base_&=0x00ff; match_=0; port_b_base_&=0x00ff; break;
        case 3: block_len_&=0xff00; interrupt_control_=0; break;
        case 4: block_len_&=0x00ff; interrupt_vector_=0; break;
        case 5: pulse_control_=0; break;
    }
    dma_reset_pointer_=u8((dma_reset_pointer_+1)%6);
    follow_count_=follow_index_=0;
}

void Bus::dmaLoad(){port_a_=port_a_base_;port_b_=port_b_base_;byte_counter_=0;dma_status_|=0x30;}
void Bus::dmaEnable(){if(dma_state_==DmaIdle)dma_state_=DmaWaitReady;}
void Bus::dmaDisable(){dma_state_=DmaIdle;dma_busreq_=false;}
bool Bus::dmaIsReady()const{return dma_force_ready_ || (dma_ready_input_==((wr5_&0x08)!=0));}
int Bus::sourceTimingClocks()const{const u8 t=(wr0_&0x04)?timing_a_:timing_b_;return std::max(1,3-int(t&3));}
int Bus::destTimingClocks()const{const u8 t=(wr0_&0x04)?timing_b_:timing_a_;return std::max(1,3-int(t&3));}
void Bus::dmaBeginSourceWait(){dma_wait_clocks_=sourceTimingClocks();dma_state_=DmaSourceWait;}

u8 Bus::readMappedForDma(u16 a)const{
    if(a<=0x5fff)return rom_?rom_->main[a]:0xff;
    if(a>=0x6000&&a<=0x6fff)return work_ram_[a-0x6000];
    if(a>=0x7000&&a<=0x73ff)return sprite_ram_[a-0x7000];
    if(a>=0x7400&&a<=0x77ff)return video_ram_[a-0x7400];
    if(a>=0x8000&&a<=0x9fff)return rom_?rom_->main[a]:0xff;
    return 0xff;
}
void Bus::writeMappedForDma(u16 a,u8 v){
    if(a>=0x6000&&a<=0x6fff)work_ram_[a-0x6000]=v;
    else if(a>=0x7000&&a<=0x73ff)sprite_ram_[a-0x7000]=v;
    else if(a>=0x7400&&a<=0x77ff)video_ram_[a-0x7400]=v;
}
void Bus::dmaDoRead(){
    const bool aSource=(wr0_&0x04)!=0;
    dma_latch_=readMappedForDma(aSource?port_a_:port_b_);
}
void Bus::dmaDoWrite(){
    const bool aSource=(wr0_&0x04)!=0;
    writeMappedForDma(aSource?port_b_:port_a_,dma_latch_);
    const bool aFixed=((wr1_>>4)&2)==2,bFixed=((wr2_>>4)&2)==2;
    if(!aFixed)port_a_=u16(port_a_+((wr1_&0x10)?1:-1));
    if(!bFixed)port_b_=u16(port_b_+((wr2_&0x10)?1:-1));
    ++byte_counter_; ++dma_transfers_;
}
void Bus::dmaFinishBlock(){
    dmaDisable(); dma_status_=0x09; if(!dmaIsReady())dma_status_|=0x02; if((wr0_&3)==1)dma_status_|=0x10;
    if(wr5_&0x20){dmaLoad();dmaEnable();}
}

void Bus::dmaClock(){
    ++dma_clocks_;
    switch(dma_state_){
        case DmaIdle: break;
        case DmaWaitReady:
            if(dmaIsReady())dma_state_=DmaRequestBus;
            break;
        case DmaRequestBus:
            dma_busreq_=true; dma_state_=DmaWaitBusAck; break;
        case DmaWaitBusAck:
            if(dma_busack_)dmaBeginSourceWait();
            break;
        case DmaSourceWait:
            if(--dma_wait_clocks_<=0){dmaDoRead();dma_wait_clocks_=destTimingClocks();dma_state_=DmaDestWait;}
            break;
        case DmaDestWait:
            if(--dma_wait_clocks_<=0){
                // MAME/Z8410 treats BLOCKLEN as the final byte-counter value,
                // therefore N programs N+1 bytes (DK3 uses 0x019f => 0x01a0).
                const bool final=(block_len_!=0 && byte_counter_==block_len_);
                dmaDoWrite();
                if(final){dmaFinishBlock();break;}
                const int mode=(wr4_>>5)&3;
                if(mode==0){ // byte/single mode always returns the bus after one byte
                    dma_busreq_=false; dma_state_=DmaWaitReady;
                }else if(mode==3){
                    dmaFinishBlock();
                }else if(!dmaIsReady()){
                    if(mode==2)dma_busreq_=false; // burst/demand yields the bus
                    // Continuous mode deliberately retains BUSREQ while RDY is low.
                    dma_state_=DmaWaitReady;
                }else dmaBeginSourceWait();
            }
            break;
    }
}

void Bus::clockDmaWhileCpuRuns(int mainT){
    if(mainT<=0)return;
    dma_phase_+=u64(mainT)*96ULL;
    while(dma_phase_>=125ULL){dma_phase_-=125ULL;dmaClock();}
}
void Bus::clockDmaHeldMainCpuCycle(){
    ++dma_hold_main_cycles_;
    dma_phase_+=96ULL;
    while(dma_phase_>=125ULL){dma_phase_-=125ULL;dmaClock();}
}

} // namespace board_donkeykong3
