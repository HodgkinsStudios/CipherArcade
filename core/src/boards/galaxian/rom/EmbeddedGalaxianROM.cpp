#include "../../../runtime_rom.hpp"
#include <algorithm>
#include <iterator>
#define _gal_u_start (::arcade::runtime::begin("rom/galmidw.u"))
#define _gal_u_begin (::arcade::runtime::begin("rom/galmidw.u"))
#define _gal_u_end (::arcade::runtime::end("rom/galmidw.u"))
#define _gal_v_start (::arcade::runtime::begin("rom/galmidw.v"))
#define _gal_v_begin (::arcade::runtime::begin("rom/galmidw.v"))
#define _gal_v_end (::arcade::runtime::end("rom/galmidw.v"))
#define _gal_w_start (::arcade::runtime::begin("rom/galmidw.w"))
#define _gal_w_begin (::arcade::runtime::begin("rom/galmidw.w"))
#define _gal_w_end (::arcade::runtime::end("rom/galmidw.w"))
#define _gal_y_start (::arcade::runtime::begin("rom/galmidw.y"))
#define _gal_y_begin (::arcade::runtime::begin("rom/galmidw.y"))
#define _gal_y_end (::arcade::runtime::end("rom/galmidw.y"))
#define _gal_7l_start (::arcade::runtime::begin("rom/7l"))
#define _gal_7l_begin (::arcade::runtime::begin("rom/7l"))
#define _gal_7l_end (::arcade::runtime::end("rom/7l"))
#define _gal_1h_start (::arcade::runtime::begin("rom/1h.bin"))
#define _gal_1h_begin (::arcade::runtime::begin("rom/1h.bin"))
#define _gal_1h_end (::arcade::runtime::end("rom/1h.bin"))
#define _gal_1k_start (::arcade::runtime::begin("rom/1k.bin"))
#define _gal_1k_begin (::arcade::runtime::begin("rom/1k.bin"))
#define _gal_1k_end (::arcade::runtime::end("rom/1k.bin"))
#define _gal_prom_start (::arcade::runtime::begin("rom/6l.bpr"))
#define _gal_prom_begin (::arcade::runtime::begin("rom/6l.bpr"))
#define _gal_prom_end (::arcade::runtime::end("rom/6l.bpr"))
// Created by Jacob Hodgkins.
#include "EmbeddedGalaxianROM.h"
#include <algorithm>
#include <cstddef>

namespace {
extern "C" {








}










template<class V> bool appendExact(V& dst,std::size_t off,const unsigned char* b,const unsigned char* e,std::size_t n){
    const std::size_t size=static_cast<std::size_t>(e-b); if(size!=n||off+n>dst.size())return false;
    std::copy(b,e,dst.begin()+static_cast<std::ptrdiff_t>(off)); return true;
}
}
namespace board_galaxian {
bool loadEmbeddedGalaxianSet(EmbeddedGalaxianSet& out,std::string& error){
    error.clear(); out.program.assign(0x4000,0xff); out.graphics.assign(0x1000,0); out.colorProm.assign(0x20,0);
    bool ok=true;
    ok&=appendExact(out.program,0x0000,_gal_u_start,_gal_u_end,0x800);
    ok&=appendExact(out.program,0x0800,_gal_v_start,_gal_v_end,0x800);
    ok&=appendExact(out.program,0x1000,_gal_w_start,_gal_w_end,0x800);
    ok&=appendExact(out.program,0x1800,_gal_y_start,_gal_y_end,0x800);
    ok&=appendExact(out.program,0x2000,_gal_7l_start,_gal_7l_end,0x800);
    ok&=appendExact(out.graphics,0x0000,_gal_1h_start,_gal_1h_end,0x800);
    ok&=appendExact(out.graphics,0x0800,_gal_1k_start,_gal_1k_end,0x800);
    ok&=appendExact(out.colorProm,0x0000,_gal_prom_start,_gal_prom_end,0x20);
    if(!ok){error="Embedded Galaxian ROM sizes do not match the canonical set.";return false;} return true;
}
}
