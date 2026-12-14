#include "../../../runtime_rom.hpp"
#include <algorithm>
#include <iterator>
#define ea_ic69_start (::arcade::runtime::begin("rom/ea-ic69.bin"))
#define ea_ic69_begin (::arcade::runtime::begin("rom/ea-ic69.bin"))
#define ea_ic69_end (::arcade::runtime::end("rom/ea-ic69.bin"))
#define ea_ic68_start (::arcade::runtime::begin("rom/ea-ic68.bin"))
#define ea_ic68_begin (::arcade::runtime::begin("rom/ea-ic68.bin"))
#define ea_ic68_end (::arcade::runtime::end("rom/ea-ic68.bin"))
#define ea_ic67_start (::arcade::runtime::begin("rom/ea-ic67.bin"))
#define ea_ic67_begin (::arcade::runtime::begin("rom/ea-ic67.bin"))
#define ea_ic67_end (::arcade::runtime::end("rom/ea-ic67.bin"))
#define ea_ic66_start (::arcade::runtime::begin("rom/ea-ic66.bin"))
#define ea_ic66_begin (::arcade::runtime::begin("rom/ea-ic66.bin"))
#define ea_ic66_end (::arcade::runtime::end("rom/ea-ic66.bin"))
#define ea_ic65_start (::arcade::runtime::begin("rom/ea-ic65.bin"))
#define ea_ic65_begin (::arcade::runtime::begin("rom/ea-ic65.bin"))
#define ea_ic65_end (::arcade::runtime::end("rom/ea-ic65.bin"))
#define ea_ic64_start (::arcade::runtime::begin("rom/ea-ic64.bin"))
#define ea_ic64_begin (::arcade::runtime::begin("rom/ea-ic64.bin"))
#define ea_ic64_end (::arcade::runtime::end("rom/ea-ic64.bin"))
#define ea_ic55_start (::arcade::runtime::begin("rom/ea-ic55.bin"))
#define ea_ic55_begin (::arcade::runtime::begin("rom/ea-ic55.bin"))
#define ea_ic55_end (::arcade::runtime::end("rom/ea-ic55.bin"))
#define ea_ic54_start (::arcade::runtime::begin("rom/ea-ic54.bin"))
#define ea_ic54_begin (::arcade::runtime::begin("rom/ea-ic54.bin"))
#define ea_ic54_end (::arcade::runtime::end("rom/ea-ic54.bin"))
#define ea_ic70_start (::arcade::runtime::begin("rom/ea-ic70.bin"))
#define ea_ic70_begin (::arcade::runtime::begin("rom/ea-ic70.bin"))
#define ea_ic70_end (::arcade::runtime::end("rom/ea-ic70.bin"))
#define ea_ic71_start (::arcade::runtime::begin("rom/ea-ic71.bin"))
#define ea_ic71_begin (::arcade::runtime::begin("rom/ea-ic71.bin"))
#define ea_ic71_end (::arcade::runtime::end("rom/ea-ic71.bin"))
#define ea_mcu_start (::arcade::runtime::begin("rom/ba3.11"))
#define ea_mcu_begin (::arcade::runtime::begin("rom/ba3.11"))
#define ea_mcu_end (::arcade::runtime::end("rom/ba3.11"))
#define ea_g1_start (::arcade::runtime::begin("rom/ea-ic1.bin"))
#define ea_g1_begin (::arcade::runtime::begin("rom/ea-ic1.bin"))
#define ea_g1_end (::arcade::runtime::end("rom/ea-ic1.bin"))
#define ea_g2_start (::arcade::runtime::begin("rom/ea-ic2.bin"))
#define ea_g2_begin (::arcade::runtime::begin("rom/ea-ic2.bin"))
#define ea_g2_end (::arcade::runtime::end("rom/ea-ic2.bin"))
#define ea_g3_start (::arcade::runtime::begin("rom/ea-ic3.bin"))
#define ea_g3_begin (::arcade::runtime::begin("rom/ea-ic3.bin"))
#define ea_g3_end (::arcade::runtime::end("rom/ea-ic3.bin"))
#define ea_g4_start (::arcade::runtime::begin("rom/ea-ic4.bin"))
#define ea_g4_begin (::arcade::runtime::begin("rom/ea-ic4.bin"))
#define ea_g4_end (::arcade::runtime::end("rom/ea-ic4.bin"))
#define ea_g5_start (::arcade::runtime::begin("rom/ea-ic5.bin"))
#define ea_g5_begin (::arcade::runtime::begin("rom/ea-ic5.bin"))
#define ea_g5_end (::arcade::runtime::end("rom/ea-ic5.bin"))
#define ea_g6_start (::arcade::runtime::begin("rom/ea-ic6.bin"))
#define ea_g6_begin (::arcade::runtime::begin("rom/ea-ic6.bin"))
#define ea_g6_end (::arcade::runtime::end("rom/ea-ic6.bin"))
#define ea_g7_start (::arcade::runtime::begin("rom/ea-ic7.bin"))
#define ea_g7_begin (::arcade::runtime::begin("rom/ea-ic7.bin"))
#define ea_g7_end (::arcade::runtime::end("rom/ea-ic7.bin"))
#define ea_g8_start (::arcade::runtime::begin("rom/ea-ic8.bin"))
#define ea_g8_begin (::arcade::runtime::begin("rom/ea-ic8.bin"))
#define ea_g8_end (::arcade::runtime::end("rom/ea-ic8.bin"))
#define ea_prom_start (::arcade::runtime::begin("rom/eb16.22"))
#define ea_prom_begin (::arcade::runtime::begin("rom/eb16.22"))
#define ea_prom_end (::arcade::runtime::end("rom/eb16.22"))
#include "EmbeddedElevatorActionROM.h"
#include "RomSet.h"
#include <vector>



 
 
 
 
 

 
 
 
 


namespace board_elevatoraction {
namespace { struct F { const char* n; const u8* d; std::size_t s; }; }
bool loadEmbeddedElevatorActionROM(RomSet& set, std::string& error) {
    const F f[] = {
        {"ea-ic69.bin",ea_ic69_start,0x1000},{"ea-ic68.bin",ea_ic68_start,0x1000},
        {"ea-ic67.bin",ea_ic67_start,0x1000},{"ea-ic66.bin",ea_ic66_start,0x1000},
        {"ea-ic65.bin",ea_ic65_start,0x1000},{"ea-ic64.bin",ea_ic64_start,0x1000},
        {"ea-ic55.bin",ea_ic55_start,0x1000},{"ea-ic54.bin",ea_ic54_start,0x1000},
        {"ea-ic70.bin",ea_ic70_start,0x1000},{"ea-ic71.bin",ea_ic71_start,0x1000},
        {"ba3.11",ea_mcu_start,0x0800},
        {"ea-ic1.bin",ea_g1_start,0x1000},{"ea-ic2.bin",ea_g2_start,0x1000},
        {"ea-ic3.bin",ea_g3_start,0x1000},{"ea-ic4.bin",ea_g4_start,0x1000},
        {"ea-ic5.bin",ea_g5_start,0x1000},{"ea-ic6.bin",ea_g6_start,0x1000},
        {"ea-ic7.bin",ea_g7_start,0x1000},{"ea-ic8.bin",ea_g8_start,0x1000},
        {"eb16.22",ea_prom_start,0x0100}
    };
    std::vector<RomMemoryFile> views;
    for (std::size_t i=0;i<sizeof(f)/sizeof(f[0]);++i) views.push_back(RomMemoryFile{f[i].n,f[i].d,f[i].s});
    return set.loadMemory(views,"embedded://ElevatorAction",error);
}
} // namespace board_elevatoraction
