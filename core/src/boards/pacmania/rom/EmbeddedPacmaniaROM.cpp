#include "../../../runtime_rom.hpp"
#include <algorithm>
#include <iterator>
#define chip_0_start (::arcade::runtime::begin("systemfiles/ROM/pn_prg-6.bin"))
#define chip_0_begin (::arcade::runtime::begin("systemfiles/ROM/pn_prg-6.bin"))
#define chip_0_end (::arcade::runtime::end("systemfiles/ROM/pn_prg-6.bin"))
#define chip_1_start (::arcade::runtime::begin("systemfiles/ROM/pn2_p7.bin"))
#define chip_1_begin (::arcade::runtime::begin("systemfiles/ROM/pn2_p7.bin"))
#define chip_1_end (::arcade::runtime::end("systemfiles/ROM/pn2_p7.bin"))
#define chip_2_start (::arcade::runtime::begin("systemfiles/ROM/pn2_s0.bin"))
#define chip_2_begin (::arcade::runtime::begin("systemfiles/ROM/pn2_s0.bin"))
#define chip_2_end (::arcade::runtime::end("systemfiles/ROM/pn2_s0.bin"))
#define chip_3_start (::arcade::runtime::begin("systemfiles/ROM/pn2_s1.bin"))
#define chip_3_begin (::arcade::runtime::begin("systemfiles/ROM/pn2_s1.bin"))
#define chip_3_end (::arcade::runtime::end("systemfiles/ROM/pn2_s1.bin"))
#define chip_4_start (::arcade::runtime::begin("systemfiles/ROM/cus64-64a1.mcu"))
#define chip_4_begin (::arcade::runtime::begin("systemfiles/ROM/cus64-64a1.mcu"))
#define chip_4_end (::arcade::runtime::end("systemfiles/ROM/cus64-64a1.mcu"))
#define chip_5_start (::arcade::runtime::begin("systemfiles/ROM/pn2_v0.bin"))
#define chip_5_begin (::arcade::runtime::begin("systemfiles/ROM/pn2_v0.bin"))
#define chip_5_end (::arcade::runtime::end("systemfiles/ROM/pn2_v0.bin"))
#define chip_6_start (::arcade::runtime::begin("systemfiles/ROM/pn2_c8.bin"))
#define chip_6_begin (::arcade::runtime::begin("systemfiles/ROM/pn2_c8.bin"))
#define chip_6_end (::arcade::runtime::end("systemfiles/ROM/pn2_c8.bin"))
#define chip_7_start (::arcade::runtime::begin("systemfiles/ROM/pn_chr-0.bin"))
#define chip_7_begin (::arcade::runtime::begin("systemfiles/ROM/pn_chr-0.bin"))
#define chip_7_end (::arcade::runtime::end("systemfiles/ROM/pn_chr-0.bin"))
#define chip_8_start (::arcade::runtime::begin("systemfiles/ROM/pn_chr-1.bin"))
#define chip_8_begin (::arcade::runtime::begin("systemfiles/ROM/pn_chr-1.bin"))
#define chip_8_end (::arcade::runtime::end("systemfiles/ROM/pn_chr-1.bin"))
#define chip_9_start (::arcade::runtime::begin("systemfiles/ROM/pn_chr-2.bin"))
#define chip_9_begin (::arcade::runtime::begin("systemfiles/ROM/pn_chr-2.bin"))
#define chip_9_end (::arcade::runtime::end("systemfiles/ROM/pn_chr-2.bin"))
#define chip_10_start (::arcade::runtime::begin("systemfiles/ROM/pn_chr-3.bin"))
#define chip_10_begin (::arcade::runtime::begin("systemfiles/ROM/pn_chr-3.bin"))
#define chip_10_end (::arcade::runtime::end("systemfiles/ROM/pn_chr-3.bin"))
#define chip_11_start (::arcade::runtime::begin("systemfiles/ROM/pn_obj-0.bin"))
#define chip_11_begin (::arcade::runtime::begin("systemfiles/ROM/pn_obj-0.bin"))
#define chip_11_end (::arcade::runtime::end("systemfiles/ROM/pn_obj-0.bin"))
#define chip_12_start (::arcade::runtime::begin("systemfiles/ROM/pnx_obj1.bin"))
#define chip_12_begin (::arcade::runtime::begin("systemfiles/ROM/pnx_obj1.bin"))
#define chip_12_end (::arcade::runtime::end("systemfiles/ROM/pnx_obj1.bin"))














#include "EmbeddedPacmaniaROM.h"
#include <algorithm>
#include <cstring>



namespace board_pacmania {
namespace {
struct Slice { std::size_t off, len; };
enum { P6, P7, S0, S1, MCU, VOICE, MASK, C0, C1, C2, C3, O0, O1, COUNT };
static const Slice k[COUNT] = {
    {0x00000,0x20000}, {0x20000,0x10000}, {0x30000,0x10000}, {0x40000,0x10000},
    {0x50000,0x01000}, {0x51000,0x10000}, {0x61000,0x10000}, {0x71000,0x20000},
    {0x91000,0x20000}, {0xb1000,0x20000}, {0xd1000,0x20000}, {0xf1000,0x20000},
    {0x111000,0x20000}
};
void cp(std::vector<u8>& dst,std::size_t d,const u8* src,std::size_t n){std::copy(src,src+n,dst.begin()+static_cast<std::ptrdiff_t>(d));}
}

std::size_t EmbeddedPacmaniaROM::embeddedSize(){return 0x131000;}

bool EmbeddedPacmaniaROM::buildRegions(PacmaniaRomRegions& r,std::string& error){
    std::vector<u8> joined;joined.insert(joined.end(),chip_0_start,chip_0_start+131072);joined.insert(joined.end(),chip_1_start,chip_1_start+65536);joined.insert(joined.end(),chip_2_start,chip_2_start+65536);joined.insert(joined.end(),chip_3_start,chip_3_start+65536);joined.insert(joined.end(),chip_4_start,chip_4_start+4096);joined.insert(joined.end(),chip_5_start,chip_5_start+65536);joined.insert(joined.end(),chip_6_start,chip_6_start+65536);joined.insert(joined.end(),chip_7_start,chip_7_start+131072);joined.insert(joined.end(),chip_8_start,chip_8_start+131072);joined.insert(joined.end(),chip_9_start,chip_9_start+131072);joined.insert(joined.end(),chip_10_start,chip_10_start+131072);joined.insert(joined.end(),chip_11_start,chip_11_start+131072);joined.insert(joined.end(),chip_12_start,chip_12_start+131072);const u8* blob=joined.data();
    const std::size_t need=0x131000;
    if(embeddedSize()<need){error="embedded Pac-Mania ROM blob is truncated";return false;}
    r.mainrom.assign(0x400000,0xff);r.audiocpu.assign(0x20000,0xff);r.mcu.assign(0x1000,0xff);
    r.voice.assign(0xc0000,0xff);r.mask.assign(0x20000,0xff);r.chars.assign(0x100000,0xff);r.sprites.assign(0x100000,0xff);
    const u8* p6=blob+k[P6].off; for(int i=0;i<4;i++)cp(r.mainrom,0x300000+i*0x20000,p6,0x20000);
    const u8* p7=blob+k[P7].off; for(int i=0;i<8;i++)cp(r.mainrom,0x380000+i*0x10000,p7,0x10000);
    // System 1 PRG7 wiring: A16 is inverted, A17/A18 are not connected.
    for(std::size_t i=0x380000;i<0x400000;i++) if((i&0x10000)==0) std::swap(r.mainrom[i],r.mainrom[i+0x10000]);
    cp(r.audiocpu,0x00000,blob+k[S0].off,k[S0].len);cp(r.audiocpu,0x10000,blob+k[S1].off,k[S1].len);
    cp(r.mcu,0,blob+k[MCU].off,k[MCU].len);
    cp(r.voice,0,blob+k[VOICE].off,k[VOICE].len);cp(r.voice,0x10000,blob+k[VOICE].off,k[VOICE].len);
    cp(r.mask,0,blob+k[MASK].off,k[MASK].len);
    cp(r.chars,0x00000,blob+k[C0].off,k[C0].len);cp(r.chars,0x20000,blob+k[C1].off,k[C1].len);
    cp(r.chars,0x40000,blob+k[C2].off,k[C2].len);cp(r.chars,0x60000,blob+k[C3].off,k[C3].len);
    cp(r.sprites,0x00000,blob+k[O0].off,k[O0].len);cp(r.sprites,0x20000,blob+k[O1].off,k[O1].len);
    error.clear();return true;
}
}
