#include "SaintDragonAudio.h"
#include "../core/Timing.h"
#include <algorithm>
#include <cstring>
namespace board_saintdragon {
SaintDragonAudio::SaintDragonAudio():ring_(192000){reset();}
void SaintDragonAudio::resetYm(){
 ym_addr_=0;
#ifdef STDRAGON_STUB_CORES
 std::memset(&opm_,0,sizeof(opm_));
#else
 OPM_Reset(&opm_,opm_flags_none);
#endif
}
void SaintDragonAudio::resetOkis(){oki_[0].reset();oki_[1].reset();}
void SaintDragonAudio::resetChips(){resetYm();resetOkis();}
void SaintDragonAudio::reset(){sound_cycles_=host_acc_=oki_acc_=0;ring_start_=ring_count_=0;ring_base_=samples_generated_=0;resetChips();}
void SaintDragonAudio::clockOpm(){
#ifndef STDRAGON_STUB_CORES
 int32_t out[2]={0,0};u8 sh1=0,sh2=0,so=0;OPM_Clock(&opm_,out,&sh1,&sh2,&so);
#else
 opm_.dac_output[0]=opm_.dac_output[1]=0;
#endif
}
void SaintDragonAudio::ymWriteAddress(u8 v){ym_addr_=v;
#ifndef STDRAGON_STUB_CORES
 OPM_Write(&opm_,0,v);
#endif
}
void SaintDragonAudio::ymWriteData(u8 v){
#ifndef STDRAGON_STUB_CORES
 OPM_Write(&opm_,1,v);
#else
 (void)v;
#endif
}
u8 SaintDragonAudio::ymStatus()const{
#ifndef STDRAGON_STUB_CORES
 return OPM_Read(const_cast<opm_t*>(&opm_),1);
#else
 return 0;
#endif
}
bool SaintDragonAudio::ymIrq()const{
#ifndef STDRAGON_STUB_CORES
 return OPM_ReadIRQ(const_cast<opm_t*>(&opm_))!=0;
#else
 return false;
#endif
}
StereoSample SaintDragonAudio::mixNow()const{
    const s32 oki=oki_[0].output()+oki_[1].output();
    // Mega System 1 routes YM2151 L/R at 0.80 and each OKI to both channels
    // at 0.30. Clamp only after those board-level gains are applied.
    s32 l=static_cast<s32>(opm_.dac_output[0])*4/5+oki*3/10;
    s32 r=static_cast<s32>(opm_.dac_output[1])*4/5+oki*3/10;
    l=std::max<s32>(-32768,std::min<s32>(32767,l));
    r=std::max<s32>(-32768,std::min<s32>(32767,r));
    StereoSample s;s.left=static_cast<s16>(l);s.right=static_cast<s16>(r);return s;
}
void SaintDragonAudio::append(StereoSample s){
    if(ring_count_<ring_.size()){
        std::size_t pos=ring_start_+ring_count_;
        if(pos>=ring_.size())pos-=ring_.size();
        ring_[pos]=s;++ring_count_;
    }else{
        ring_[ring_start_]=s;
        if(++ring_start_==ring_.size())ring_start_=0;
        ++ring_base_;
    }
    ++samples_generated_;
}
void SaintDragonAudio::advanceSoundCycles(int cycles){
    if(cycles<=0)return;

    // Event-driven divider scheduling.  The YM2151 still receives every one
    // of its exact 3.5 MHz clocks, but the much slower 30.303 kHz OKI and
    // 192 kHz host-output divider tests are performed only when their next
    // edge can actually occur.  CPU callbacks split this function at every
    // sound I/O access, so there is no externally visible event inside a
    // skipped span.  At a coincident edge the hardware order is preserved:
    // YM clock first, then OKI nibble, then host sample capture.
    const u64 okiStep=SaintDragonTiming::OkiClockHz;
    const u64 okiLimit=static_cast<u64>(SaintDragonTiming::SoundClockHz)*132u;
    const u64 hostStep=SaintDragonTiming::HostAudioRate;
    const u64 hostLimit=SaintDragonTiming::SoundClockHz;

    while(cycles>0){
        const u64 hostNeed=hostLimit-host_acc_;
        const u64 okiNeed=okiLimit-oki_acc_;
        const int toHost=static_cast<int>((hostNeed+hostStep-1u)/hostStep);
        const int toOki=static_cast<int>((okiNeed+okiStep-1u)/okiStep);
        const int step=std::min(cycles,std::min(toHost,toOki));

        const u64 before=sound_cycles_;
        const u64 after=before+static_cast<u64>(step);
        const u64 opmClocks=(after>>1)-(before>>1);
        for(u64 i=0;i<opmClocks;++i)clockOpm();
        sound_cycles_=after;

        oki_acc_+=okiStep*static_cast<u64>(step);
        host_acc_+=hostStep*static_cast<u64>(step);
        cycles-=step;

        if(oki_acc_>=okiLimit){
            oki_acc_-=okiLimit;
            oki_[0].clockNibble();oki_[1].clockNibble();
        }
        if(host_acc_>=hostLimit){
            host_acc_-=hostLimit;
            append(mixNow());
        }
    }
}
void SaintDragonAudio::copySamplesSince(u64 absoluteIndex,std::vector<StereoSample>&out,u64&nextIndex)const{
    const u64 end=ring_base_+ring_count_;
    u64 begin=std::max(absoluteIndex,ring_base_);
    if(begin>end)begin=end;
    const std::size_t count=static_cast<std::size_t>(end-begin);
    out.resize(count);
    if(count){
        std::size_t pos=ring_start_+static_cast<std::size_t>(begin-ring_base_);
        if(pos>=ring_.size())pos-=ring_.size();
        const std::size_t first=std::min(count,ring_.size()-pos);
        std::copy_n(ring_.data()+pos,first,out.data());
        if(first<count)std::copy_n(ring_.data(),count-first,out.data()+first);
    }
    nextIndex=end;
}
}
