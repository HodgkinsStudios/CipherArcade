#include "../../../runtime_rom.hpp"
#include <algorithm>
#include <iterator>
#define pl_01b_start (::arcade::runtime::begin("rom/pl5_01b.8b"))
#define pl_01b_begin (::arcade::runtime::begin("rom/pl5_01b.8b"))
#define pl_01b_end (::arcade::runtime::end("rom/pl5_01b.8b"))
#define pl_02_start (::arcade::runtime::begin("rom/pl5_02.8d"))
#define pl_02_begin (::arcade::runtime::begin("rom/pl5_02.8d"))
#define pl_02_end (::arcade::runtime::end("rom/pl5_02.8d"))
#define pl_3_start (::arcade::runtime::begin("rom/pl1_3.8e"))
#define pl_3_begin (::arcade::runtime::begin("rom/pl1_3.8e"))
#define pl_3_end (::arcade::runtime::end("rom/pl1_3.8e"))
#define pl_4_start (::arcade::runtime::begin("rom/pl1_4.8f"))
#define pl_4_begin (::arcade::runtime::begin("rom/pl1_4.8f"))
#define pl_4_end (::arcade::runtime::end("rom/pl1_4.8f"))
#define pl_5_start (::arcade::runtime::begin("rom/pl1_5.8h"))
#define pl_5_begin (::arcade::runtime::begin("rom/pl1_5.8h"))
#define pl_5_end (::arcade::runtime::end("rom/pl1_5.8h"))
#define pl_6_start (::arcade::runtime::begin("rom/pl3_6.8j"))
#define pl_6_begin (::arcade::runtime::begin("rom/pl3_6.8j"))
#define pl_6_end (::arcade::runtime::end("rom/pl3_6.8j"))
#define pl_mcu_start (::arcade::runtime::begin("rom/cus60-60a1.mcu"))
#define pl_mcu_begin (::arcade::runtime::begin("rom/cus60-60a1.mcu"))
#define pl_mcu_end (::arcade::runtime::end("rom/cus60-60a1.mcu"))
#define pl_sub_start (::arcade::runtime::begin("rom/pl1_7.3e"))
#define pl_sub_begin (::arcade::runtime::begin("rom/pl1_7.3e"))
#define pl_sub_end (::arcade::runtime::end("rom/pl1_7.3e"))
#define pl_fg_start (::arcade::runtime::begin("rom/pl2_12.6n"))
#define pl_fg_begin (::arcade::runtime::begin("rom/pl2_12.6n"))
#define pl_fg_end (::arcade::runtime::end("rom/pl2_12.6n"))
#define pl_bg_start (::arcade::runtime::begin("rom/pl4_13.6t"))
#define pl_bg_begin (::arcade::runtime::begin("rom/pl4_13.6t"))
#define pl_bg_end (::arcade::runtime::end("rom/pl4_13.6t"))
#define pl_s0_start (::arcade::runtime::begin("rom/pl1-9.6f"))
#define pl_s0_begin (::arcade::runtime::begin("rom/pl1-9.6f"))
#define pl_s0_end (::arcade::runtime::end("rom/pl1-9.6f"))
#define pl_s1_start (::arcade::runtime::begin("rom/pl1-8.6e"))
#define pl_s1_begin (::arcade::runtime::begin("rom/pl1-8.6e"))
#define pl_s1_end (::arcade::runtime::end("rom/pl1-8.6e"))
#define pl_s2_start (::arcade::runtime::begin("rom/pl1-10.7e"))
#define pl_s2_begin (::arcade::runtime::begin("rom/pl1-10.7e"))
#define pl_s2_end (::arcade::runtime::end("rom/pl1-10.7e"))
#define pl_s3_start (::arcade::runtime::begin("rom/pl1-11.7f"))
#define pl_s3_begin (::arcade::runtime::begin("rom/pl1-11.7f"))
#define pl_s3_end (::arcade::runtime::end("rom/pl1-11.7f"))
#define pl_prg_start (::arcade::runtime::begin("rom/pl1-2.1t"))
#define pl_prg_begin (::arcade::runtime::begin("rom/pl1-2.1t"))
#define pl_prg_end (::arcade::runtime::end("rom/pl1-2.1t"))
#define pl_prb_start (::arcade::runtime::begin("rom/pl1-1.1r"))
#define pl_prb_begin (::arcade::runtime::begin("rom/pl1-1.1r"))
#define pl_prb_end (::arcade::runtime::end("rom/pl1-1.1r"))
#define pl_pf_start (::arcade::runtime::begin("rom/pl1-5.5t"))
#define pl_pf_begin (::arcade::runtime::begin("rom/pl1-5.5t"))
#define pl_pf_end (::arcade::runtime::end("rom/pl1-5.5t"))
#define pl_pb_start (::arcade::runtime::begin("rom/pl1-4.4n"))
#define pl_pb_begin (::arcade::runtime::begin("rom/pl1-4.4n"))
#define pl_pb_end (::arcade::runtime::end("rom/pl1-4.4n"))
#define pl_ps_start (::arcade::runtime::begin("rom/pl1-3.6l"))
#define pl_ps_begin (::arcade::runtime::begin("rom/pl1-3.6l"))
#define pl_ps_end (::arcade::runtime::end("rom/pl1-3.6l"))
#include "EmbeddedPaclandROM.h"
#include <cstddef>


 
   
 
 
   
    

namespace board_pacland {
static void add(std::vector<u8>& v,const unsigned char* p,std::size_t n){v.insert(v.end(),p,p+n);}
bool loadEmbeddedPaclandROM(PaclandROMData& o,std::string& error){
    o=PaclandROMData();
    add(o.fixed,pl_01b_start,0x4000);add(o.fixed,pl_02_start,0x4000);
    add(o.banked,pl_3_start,0x4000);add(o.banked,pl_4_start,0x4000);add(o.banked,pl_5_start,0x4000);add(o.banked,pl_6_start,0x4000);
    add(o.mcu_internal,pl_mcu_start,0x1000);add(o.mcu_sub,pl_sub_start,0x2000);
    add(o.fg,pl_fg_start,0x2000);add(o.bg,pl_bg_start,0x2000);
    add(o.sprites,pl_s0_start,0x4000);add(o.sprites,pl_s1_start,0x4000);add(o.sprites,pl_s2_start,0x4000);add(o.sprites,pl_s3_start,0x4000);
    add(o.proms,pl_prg_start,0x400);add(o.proms,pl_prb_start,0x400);add(o.proms,pl_pf_start,0x400);add(o.proms,pl_pb_start,0x400);add(o.proms,pl_ps_start,0x400);
    if(o.fixed.size()!=0x8000||o.banked.size()!=0x10000||o.mcu_internal.size()!=0x1000||o.mcu_sub.size()!=0x2000||o.fg.size()!=0x2000||o.bg.size()!=0x2000||o.sprites.size()!=0x10000||o.proms.size()!=0x1400){error="Internal embedded Pac-Land ROM layout error.";return false;}
    error.clear();return true;
}
}
