#pragma once
#include "../core/Types.h"
#include "OkiM6295.h"
#include <vector>
#ifdef STDRAGON_STUB_CORES
struct opm_t { int32_t dac_output[2]; };
#else
extern "C" {
#include "../thirdparty/nuked-opm/opm.h"
}
#endif
namespace board_saintdragon {
class SaintDragonAudio {
public:
    SaintDragonAudio();
    void reset();
    void resetChips();
    void resetYm();
    void resetOkis();
    void setRoms(const std::vector<u8>* a,const std::vector<u8>* b){oki_[0].setRom(a);oki_[1].setRom(b);}
    void ymWriteAddress(u8 v); void ymWriteData(u8 v); u8 ymStatus() const; bool ymIrq() const;
    void okiWrite(int chip,u8 v){if(chip>=0&&chip<2)oki_[chip].write(v);} u8 okiStatus(int chip)const{return chip>=0&&chip<2?oki_[chip].status():0;}
    void advanceSoundCycles(int cycles);
    void copySamplesSince(u64 absoluteIndex,std::vector<StereoSample>& out,u64& nextIndex)const;
    u64 samplesGenerated()const{return samples_generated_;}
private:
    void append(StereoSample s); StereoSample mixNow()const; void clockOpm();
    opm_t opm_{}; u8 ym_addr_=0; OkiM6295 oki_[2];
    u64 sound_cycles_=0, host_acc_=0, oki_acc_=0;
    std::vector<StereoSample> ring_; std::size_t ring_start_=0,ring_count_=0; u64 ring_base_=0,samples_generated_=0;
};
}
