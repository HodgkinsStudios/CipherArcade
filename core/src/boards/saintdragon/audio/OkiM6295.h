#pragma once
#include "../core/Types.h"
#include <array>
#include <vector>
namespace board_saintdragon {
class OkiM6295 {
public:
    OkiM6295();
    void reset();
    void setRom(const std::vector<u8>* rom){rom_=rom;}
    void write(u8 data);
    u8 status() const;
    void clockNibble();
    s32 output() const { return mixed_output_; }
private:
    struct Voice { bool active=false,release_pending=false; u32 pos=0,end=0; bool high=true; int signal=0,step=0,volume=0; };
    void startVoice(int v,int sample,int vol);
    static int decodeNibble(Voice& v,u8 n);
    void recomputeOutput();
    const std::vector<u8>* rom_=nullptr;
    std::array<Voice,4> voices_{};
    int pending_sample_=-1;
    s32 mixed_output_=0;
};
}
