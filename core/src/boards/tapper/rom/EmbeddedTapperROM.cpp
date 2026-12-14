#include "../../../runtime_rom.hpp"
#include <algorithm>
#include <iterator>
#define pg0_start (::arcade::runtime::begin("systemfiles/rom/tappg0.bin"))
#define pg0_begin (::arcade::runtime::begin("systemfiles/rom/tappg0.bin"))
#define pg0_end (::arcade::runtime::end("systemfiles/rom/tappg0.bin"))
#define pg1_start (::arcade::runtime::begin("systemfiles/rom/tappg1.bin"))
#define pg1_begin (::arcade::runtime::begin("systemfiles/rom/tappg1.bin"))
#define pg1_end (::arcade::runtime::end("systemfiles/rom/tappg1.bin"))
#define pg2_start (::arcade::runtime::begin("systemfiles/rom/tappg2.bin"))
#define pg2_begin (::arcade::runtime::begin("systemfiles/rom/tappg2.bin"))
#define pg2_end (::arcade::runtime::end("systemfiles/rom/tappg2.bin"))
#define pg3_start (::arcade::runtime::begin("systemfiles/rom/tappg3.bin"))
#define pg3_begin (::arcade::runtime::begin("systemfiles/rom/tappg3.bin"))
#define pg3_end (::arcade::runtime::end("systemfiles/rom/tappg3.bin"))
#define sn0_start (::arcade::runtime::begin("systemfiles/rom/tapsnda7.bin"))
#define sn0_begin (::arcade::runtime::begin("systemfiles/rom/tapsnda7.bin"))
#define sn0_end (::arcade::runtime::end("systemfiles/rom/tapsnda7.bin"))
#define sn1_start (::arcade::runtime::begin("systemfiles/rom/tapsnda8.bin"))
#define sn1_begin (::arcade::runtime::begin("systemfiles/rom/tapsnda8.bin"))
#define sn1_end (::arcade::runtime::end("systemfiles/rom/tapsnda8.bin"))
#define sn2_start (::arcade::runtime::begin("systemfiles/rom/tapsnda9.bin"))
#define sn2_begin (::arcade::runtime::begin("systemfiles/rom/tapsnda9.bin"))
#define sn2_end (::arcade::runtime::end("systemfiles/rom/tapsnda9.bin"))
#define sn3_start (::arcade::runtime::begin("systemfiles/rom/tapsda10.bin"))
#define sn3_begin (::arcade::runtime::begin("systemfiles/rom/tapsda10.bin"))
#define sn3_end (::arcade::runtime::end("systemfiles/rom/tapsda10.bin"))
#define bg0_start (::arcade::runtime::begin("systemfiles/rom/tapbg0.bin"))
#define bg0_begin (::arcade::runtime::begin("systemfiles/rom/tapbg0.bin"))
#define bg0_end (::arcade::runtime::end("systemfiles/rom/tapbg0.bin"))
#define bg1_start (::arcade::runtime::begin("systemfiles/rom/tapbg1.bin"))
#define bg1_begin (::arcade::runtime::begin("systemfiles/rom/tapbg1.bin"))
#define bg1_end (::arcade::runtime::end("systemfiles/rom/tapbg1.bin"))
#define fg0_start (::arcade::runtime::begin("systemfiles/rom/tapfg0.bin"))
#define fg0_begin (::arcade::runtime::begin("systemfiles/rom/tapfg0.bin"))
#define fg0_end (::arcade::runtime::end("systemfiles/rom/tapfg0.bin"))
#define fg1_start (::arcade::runtime::begin("systemfiles/rom/tapfg1.bin"))
#define fg1_begin (::arcade::runtime::begin("systemfiles/rom/tapfg1.bin"))
#define fg1_end (::arcade::runtime::end("systemfiles/rom/tapfg1.bin"))
#define fg2_start (::arcade::runtime::begin("systemfiles/rom/tapfg2.bin"))
#define fg2_begin (::arcade::runtime::begin("systemfiles/rom/tapfg2.bin"))
#define fg2_end (::arcade::runtime::end("systemfiles/rom/tapfg2.bin"))
#define fg3_start (::arcade::runtime::begin("systemfiles/rom/tapfg3.bin"))
#define fg3_begin (::arcade::runtime::begin("systemfiles/rom/tapfg3.bin"))
#define fg3_end (::arcade::runtime::end("systemfiles/rom/tapfg3.bin"))
#define fg4_start (::arcade::runtime::begin("systemfiles/rom/tapfg4.bin"))
#define fg4_begin (::arcade::runtime::begin("systemfiles/rom/tapfg4.bin"))
#define fg4_end (::arcade::runtime::end("systemfiles/rom/tapfg4.bin"))
#define fg5_start (::arcade::runtime::begin("systemfiles/rom/tapfg5.bin"))
#define fg5_begin (::arcade::runtime::begin("systemfiles/rom/tapfg5.bin"))
#define fg5_end (::arcade::runtime::end("systemfiles/rom/tapfg5.bin"))
#define fg6_start (::arcade::runtime::begin("systemfiles/rom/tapfg6.bin"))
#define fg6_begin (::arcade::runtime::begin("systemfiles/rom/tapfg6.bin"))
#define fg6_end (::arcade::runtime::end("systemfiles/rom/tapfg6.bin"))
#define fg7_start (::arcade::runtime::begin("systemfiles/rom/tapfg7.bin"))
#define fg7_begin (::arcade::runtime::begin("systemfiles/rom/tapfg7.bin"))
#define fg7_end (::arcade::runtime::end("systemfiles/rom/tapfg7.bin"))
#define ssprom_start (::arcade::runtime::begin("systemfiles/bios/82s123.12d"))
#define ssprom_begin (::arcade::runtime::begin("systemfiles/bios/82s123.12d"))
#define ssprom_end (::arcade::runtime::end("systemfiles/bios/82s123.12d"))
#include "EmbeddedTapperROM.h"

   
   
 
   
   

namespace board_tapper { namespace { void add(std::vector<u8>&v,const unsigned char*p,size_t n){v.insert(v.end(),p,p+n);} }
bool loadEmbeddedTapperROM(TapperRomImages&o,std::string&e){o=TapperRomImages();
 add(o.maincpu,pg0_start,0x4000);add(o.maincpu,pg1_start,0x4000);add(o.maincpu,pg2_start,0x4000);add(o.maincpu,pg3_start,0x2000);
 add(o.soundcpu,sn0_start,0x1000);add(o.soundcpu,sn1_start,0x1000);add(o.soundcpu,sn2_start,0x1000);add(o.soundcpu,sn3_start,0x1000);
 // MCR gfx regions follow board socket order, not filename numeric order.
 add(o.background,bg1_start,0x4000);add(o.background,bg0_start,0x4000);
 add(o.sprites,fg1_start,0x4000);add(o.sprites,fg0_start,0x4000);add(o.sprites,fg3_start,0x4000);add(o.sprites,fg2_start,0x4000);
 add(o.sprites,fg5_start,0x4000);add(o.sprites,fg4_start,0x4000);add(o.sprites,fg7_start,0x4000);add(o.sprites,fg6_start,0x4000);
 add(o.ssioProm,ssprom_start,0x20);
 if(o.maincpu.size()!=0xe000||o.soundcpu.size()!=0x4000||o.background.size()!=0x8000||o.sprites.size()!=0x20000||o.ssioProm.size()!=0x20){e="Embedded Tapper ROM assembly failed.";return false;} e.clear();return true;}
}
