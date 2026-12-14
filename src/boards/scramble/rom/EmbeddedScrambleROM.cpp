#include "../../../runtime_rom.hpp"
#include <algorithm>
#include <iterator>
#define scr_s1_start (::arcade::runtime::begin("rom/s1.2d"))
#define scr_s1_begin (::arcade::runtime::begin("rom/s1.2d"))
#define scr_s1_end (::arcade::runtime::end("rom/s1.2d"))
#define scr_s2_start (::arcade::runtime::begin("rom/s2.2e"))
#define scr_s2_begin (::arcade::runtime::begin("rom/s2.2e"))
#define scr_s2_end (::arcade::runtime::end("rom/s2.2e"))
#define scr_s3_start (::arcade::runtime::begin("rom/s3.2f"))
#define scr_s3_begin (::arcade::runtime::begin("rom/s3.2f"))
#define scr_s3_end (::arcade::runtime::end("rom/s3.2f"))
#define scr_s4_start (::arcade::runtime::begin("rom/s4.2h"))
#define scr_s4_begin (::arcade::runtime::begin("rom/s4.2h"))
#define scr_s4_end (::arcade::runtime::end("rom/s4.2h"))
#define scr_s5_start (::arcade::runtime::begin("rom/s5.2j"))
#define scr_s5_begin (::arcade::runtime::begin("rom/s5.2j"))
#define scr_s5_end (::arcade::runtime::end("rom/s5.2j"))
#define scr_s6_start (::arcade::runtime::begin("rom/s6.2l"))
#define scr_s6_begin (::arcade::runtime::begin("rom/s6.2l"))
#define scr_s6_end (::arcade::runtime::end("rom/s6.2l"))
#define scr_s7_start (::arcade::runtime::begin("rom/s7.2m"))
#define scr_s7_begin (::arcade::runtime::begin("rom/s7.2m"))
#define scr_s7_end (::arcade::runtime::end("rom/s7.2m"))
#define scr_s8_start (::arcade::runtime::begin("rom/s8.2p"))
#define scr_s8_begin (::arcade::runtime::begin("rom/s8.2p"))
#define scr_s8_end (::arcade::runtime::end("rom/s8.2p"))
#define scr_ot1_start (::arcade::runtime::begin("rom/ot1.5c"))
#define scr_ot1_begin (::arcade::runtime::begin("rom/ot1.5c"))
#define scr_ot1_end (::arcade::runtime::end("rom/ot1.5c"))
#define scr_ot2_start (::arcade::runtime::begin("rom/ot2.5d"))
#define scr_ot2_begin (::arcade::runtime::begin("rom/ot2.5d"))
#define scr_ot2_end (::arcade::runtime::end("rom/ot2.5d"))
#define scr_ot3_start (::arcade::runtime::begin("rom/ot3.5e"))
#define scr_ot3_begin (::arcade::runtime::begin("rom/ot3.5e"))
#define scr_ot3_end (::arcade::runtime::end("rom/ot3.5e"))
#define scr_c1_start (::arcade::runtime::begin("rom/c1.5h"))
#define scr_c1_begin (::arcade::runtime::begin("rom/c1.5h"))
#define scr_c1_end (::arcade::runtime::end("rom/c1.5h"))
#define scr_c2_start (::arcade::runtime::begin("rom/c2.5f"))
#define scr_c2_begin (::arcade::runtime::begin("rom/c2.5f"))
#define scr_c2_end (::arcade::runtime::end("rom/c2.5f"))
#define scr_prom_start (::arcade::runtime::begin("rom/c01s.6e"))
#define scr_prom_begin (::arcade::runtime::begin("rom/c01s.6e"))
#define scr_prom_end (::arcade::runtime::end("rom/c01s.6e"))
#include "EmbeddedScrambleROM.h"
#include "RomSet.h"
#include <vector>

















namespace board_scramble {
bool loadEmbeddedScrambleROM(RomSet& set, std::string& error) {
    struct E { const char* n; const unsigned char* p; std::size_t z; };
    const E e[]={{"s1.2d",scr_s1_start,0x800},{"s2.2e",scr_s2_start,0x800},{"s3.2f",scr_s3_start,0x800},{"s4.2h",scr_s4_start,0x800},{"s5.2j",scr_s5_start,0x800},{"s6.2l",scr_s6_start,0x800},{"s7.2m",scr_s7_start,0x800},{"s8.2p",scr_s8_start,0x800},{"ot1.5c",scr_ot1_start,0x800},{"ot2.5d",scr_ot2_start,0x800},{"ot3.5e",scr_ot3_start,0x800},{"c1.5h",scr_c1_start,0x800},{"c2.5f",scr_c2_start,0x800},{"c01s.6e",scr_prom_start,0x20}};
    std::vector<RomMemoryFile> v; v.reserve(sizeof(e)/sizeof(e[0]));
    for (const auto& x:e) v.push_back({x.n,x.p,x.z});
    return set.loadMemory(v,error);
}
} // namespace board_scramble
