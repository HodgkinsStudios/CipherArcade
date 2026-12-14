#include "../../../runtime_rom.hpp"
#include <algorithm>
#include <iterator>
#define p5e_start (::arcade::runtime::begin("rom/dkc1-v.5e"))
#define p5e_begin (::arcade::runtime::begin("rom/dkc1-v.5e"))
#define p5e_end (::arcade::runtime::end("rom/dkc1-v.5e"))
#define p2n_start (::arcade::runtime::begin("rom/dkc1-v.2n"))
#define p2n_begin (::arcade::runtime::begin("rom/dkc1-v.2n"))
#define p2n_end (::arcade::runtime::end("rom/dkc1-v.2n"))
#define p1c_start (::arcade::runtime::begin("rom/dkc1-c.1c"))
#define p1c_begin (::arcade::runtime::begin("rom/dkc1-c.1c"))
#define p1c_end (::arcade::runtime::end("rom/dkc1-c.1c"))
#define p1d_start (::arcade::runtime::begin("rom/dkc1-c.1d"))
#define p1d_begin (::arcade::runtime::begin("rom/dkc1-c.1d"))
#define p1d_end (::arcade::runtime::end("rom/dkc1-c.1d"))
#define s7f_start (::arcade::runtime::begin("rom/dk3v.7f"))
#define s7f_begin (::arcade::runtime::begin("rom/dk3v.7f"))
#define s7f_end (::arcade::runtime::end("rom/dk3v.7f"))
#define s7e_start (::arcade::runtime::begin("rom/dk3v.7e"))
#define s7e_begin (::arcade::runtime::begin("rom/dk3v.7e"))
#define s7e_end (::arcade::runtime::end("rom/dk3v.7e"))
#define s7d_start (::arcade::runtime::begin("rom/dk3v.7d"))
#define s7d_begin (::arcade::runtime::begin("rom/dk3v.7d"))
#define s7d_end (::arcade::runtime::end("rom/dk3v.7d"))
#define s7c_start (::arcade::runtime::begin("rom/dk3v.7c"))
#define s7c_begin (::arcade::runtime::begin("rom/dk3v.7c"))
#define s7c_end (::arcade::runtime::end("rom/dk3v.7c"))
#define c3p_start (::arcade::runtime::begin("rom/dk3v.3p"))
#define c3p_begin (::arcade::runtime::begin("rom/dk3v.3p"))
#define c3p_end (::arcade::runtime::end("rom/dk3v.3p"))
#define c3n_start (::arcade::runtime::begin("rom/dk3v.3n"))
#define c3n_begin (::arcade::runtime::begin("rom/dk3v.3n"))
#define c3n_end (::arcade::runtime::end("rom/dk3v.3n"))
#define rs2_start (::arcade::runtime::begin("rom/dk3c.6h"))
#define rs2_begin (::arcade::runtime::begin("rom/dk3c.6h"))
#define rs2_end (::arcade::runtime::end("rom/dk3c.6h"))
#define rs1_start (::arcade::runtime::begin("rom/dk3c.5l"))
#define rs1_begin (::arcade::runtime::begin("rom/dk3c.5l"))
#define rs1_end (::arcade::runtime::end("rom/dk3c.5l"))
#define r7e_start (::arcade::runtime::begin("rom/dk3c.7e"))
#define r7e_begin (::arcade::runtime::begin("rom/dk3c.7e"))
#define r7e_end (::arcade::runtime::end("rom/dk3c.7e"))
#define r7d_start (::arcade::runtime::begin("rom/dk3c.7d"))
#define r7d_begin (::arcade::runtime::begin("rom/dk3c.7d"))
#define r7d_end (::arcade::runtime::end("rom/dk3c.7d"))
#define r7c_start (::arcade::runtime::begin("rom/dk3c.7c"))
#define r7c_begin (::arcade::runtime::begin("rom/dk3c.7c"))
#define r7c_end (::arcade::runtime::end("rom/dk3c.7c"))
#define r7b_start (::arcade::runtime::begin("rom/dk3c.7b"))
#define r7b_begin (::arcade::runtime::begin("rom/dk3c.7b"))
#define r7b_end (::arcade::runtime::end("rom/dk3c.7b"))

















#include "EmbeddedDonkeyKong3ROM.h"
#include <algorithm>
namespace board_donkeykong3 {
namespace {
















}
bool loadEmbeddedDonkeyKong3RomSet(EmbeddedDonkeyKong3RomSet& out,std::string& error) {
    out.main.fill(0xff); out.sound1.fill(0xff); out.sound2.fill(0xff);
    out.chars.fill(0); out.sprites.fill(0); out.proms.fill(0); out.addrProm.fill(0);
    std::copy(r7b_start,r7b_start+0x2000,out.main.begin()+0x0000);
    std::copy(r7c_start,r7c_start+0x2000,out.main.begin()+0x2000);
    std::copy(r7d_start,r7d_start+0x2000,out.main.begin()+0x4000);
    std::copy(r7e_start,r7e_start+0x2000,out.main.begin()+0x8000);
    std::copy(rs1_start,rs1_start+0x2000,out.sound1.begin());
    std::copy(rs2_start,rs2_start+0x2000,out.sound2.begin());
    std::copy(c3n_start,c3n_start+0x1000,out.chars.begin()+0x0000);
    std::copy(c3p_start,c3p_start+0x1000,out.chars.begin()+0x1000);
    std::copy(s7c_start,s7c_start+0x1000,out.sprites.begin()+0x0000);
    std::copy(s7d_start,s7d_start+0x1000,out.sprites.begin()+0x1000);
    std::copy(s7e_start,s7e_start+0x1000,out.sprites.begin()+0x2000);
    std::copy(s7f_start,s7f_start+0x1000,out.sprites.begin()+0x3000);
    std::copy(p1d_start,p1d_start+0x200,out.proms.begin()+0x000);
    std::copy(p1c_start,p1c_start+0x200,out.proms.begin()+0x200);
    std::copy(p2n_start,p2n_start+0x100,out.proms.begin()+0x400);
    std::copy(p5e_start,p5e_start+0x20,out.addrProm.begin());
    error.clear(); return true;
}
}
