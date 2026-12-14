#include "../../../runtime_rom.hpp"
#include <algorithm>
#include <iterator>
#define bb_a71_25_41_start (::arcade::runtime::begin("rom/a71-25.41"))
#define bb_a71_25_41_begin (::arcade::runtime::begin("rom/a71-25.41"))
#define bb_a71_25_41_end (::arcade::runtime::end("rom/a71-25.41"))
#define bb_a78_01_17_start (::arcade::runtime::begin("rom/a78-01.17"))
#define bb_a78_01_17_begin (::arcade::runtime::begin("rom/a78-01.17"))
#define bb_a78_01_17_end (::arcade::runtime::end("rom/a78-01.17"))
#define bb_a78_05_1_52_start (::arcade::runtime::begin("rom/a78-05-1.52"))
#define bb_a78_05_1_52_begin (::arcade::runtime::begin("rom/a78-05-1.52"))
#define bb_a78_05_1_52_end (::arcade::runtime::end("rom/a78-05-1.52"))
#define bb_a78_06_1_51_start (::arcade::runtime::begin("rom/a78-06-1.51"))
#define bb_a78_06_1_51_begin (::arcade::runtime::begin("rom/a78-06-1.51"))
#define bb_a78_06_1_51_end (::arcade::runtime::end("rom/a78-06-1.51"))
#define bb_a78_07_46_start (::arcade::runtime::begin("rom/a78-07.46"))
#define bb_a78_07_46_begin (::arcade::runtime::begin("rom/a78-07.46"))
#define bb_a78_07_46_end (::arcade::runtime::end("rom/a78-07.46"))
#define bb_a78_08_37_start (::arcade::runtime::begin("rom/a78-08.37"))
#define bb_a78_08_37_begin (::arcade::runtime::begin("rom/a78-08.37"))
#define bb_a78_08_37_end (::arcade::runtime::end("rom/a78-08.37"))
#define bb_a78_09_12_start (::arcade::runtime::begin("rom/a78-09.12"))
#define bb_a78_09_12_begin (::arcade::runtime::begin("rom/a78-09.12"))
#define bb_a78_09_12_end (::arcade::runtime::end("rom/a78-09.12"))
#define bb_a78_10_13_start (::arcade::runtime::begin("rom/a78-10.13"))
#define bb_a78_10_13_begin (::arcade::runtime::begin("rom/a78-10.13"))
#define bb_a78_10_13_end (::arcade::runtime::end("rom/a78-10.13"))
#define bb_a78_11_14_start (::arcade::runtime::begin("rom/a78-11.14"))
#define bb_a78_11_14_begin (::arcade::runtime::begin("rom/a78-11.14"))
#define bb_a78_11_14_end (::arcade::runtime::end("rom/a78-11.14"))
#define bb_a78_12_15_start (::arcade::runtime::begin("rom/a78-12.15"))
#define bb_a78_12_15_begin (::arcade::runtime::begin("rom/a78-12.15"))
#define bb_a78_12_15_end (::arcade::runtime::end("rom/a78-12.15"))
#define bb_a78_13_16_start (::arcade::runtime::begin("rom/a78-13.16"))
#define bb_a78_13_16_begin (::arcade::runtime::begin("rom/a78-13.16"))
#define bb_a78_13_16_end (::arcade::runtime::end("rom/a78-13.16"))
#define bb_a78_14_17_start (::arcade::runtime::begin("rom/a78-14.17"))
#define bb_a78_14_17_begin (::arcade::runtime::begin("rom/a78-14.17"))
#define bb_a78_14_17_end (::arcade::runtime::end("rom/a78-14.17"))
#define bb_a78_15_30_start (::arcade::runtime::begin("rom/a78-15.30"))
#define bb_a78_15_30_begin (::arcade::runtime::begin("rom/a78-15.30"))
#define bb_a78_15_30_end (::arcade::runtime::end("rom/a78-15.30"))
#define bb_a78_16_31_start (::arcade::runtime::begin("rom/a78-16.31"))
#define bb_a78_16_31_begin (::arcade::runtime::begin("rom/a78-16.31"))
#define bb_a78_16_31_end (::arcade::runtime::end("rom/a78-16.31"))
#define bb_a78_17_32_start (::arcade::runtime::begin("rom/a78-17.32"))
#define bb_a78_17_32_begin (::arcade::runtime::begin("rom/a78-17.32"))
#define bb_a78_17_32_end (::arcade::runtime::end("rom/a78-17.32"))
#define bb_a78_18_33_start (::arcade::runtime::begin("rom/a78-18.33"))
#define bb_a78_18_33_begin (::arcade::runtime::begin("rom/a78-18.33"))
#define bb_a78_18_33_end (::arcade::runtime::end("rom/a78-18.33"))
#define bb_a78_19_34_start (::arcade::runtime::begin("rom/a78-19.34"))
#define bb_a78_19_34_begin (::arcade::runtime::begin("rom/a78-19.34"))
#define bb_a78_19_34_end (::arcade::runtime::end("rom/a78-19.34"))
#define bb_a78_20_35_start (::arcade::runtime::begin("rom/a78-20.35"))
#define bb_a78_20_35_begin (::arcade::runtime::begin("rom/a78-20.35"))
#define bb_a78_20_35_end (::arcade::runtime::end("rom/a78-20.35"))
#include "EmbeddedBubbleBobbleROM.h"
#include "RomSet.h"
#include <vector>






















namespace board_bubblebobble {
struct EmbeddedFile { const char* name; const unsigned char* data; std::size_t size; };
bool loadEmbeddedBubbleBobbleROM(RomSet& romSet, std::string& error) {
    const EmbeddedFile f[] = {
        {"a71-25.41",bb_a71_25_41_start,0x100},{"a78-01.17",bb_a78_01_17_start,0x1000},
        {"a78-05-1.52",bb_a78_05_1_52_start,0x10000},{"a78-06-1.51",bb_a78_06_1_51_start,0x8000},
        {"a78-07.46",bb_a78_07_46_start,0x8000},{"a78-08.37",bb_a78_08_37_start,0x8000},
        {"a78-09.12",bb_a78_09_12_start,0x8000},{"a78-10.13",bb_a78_10_13_start,0x8000},
        {"a78-11.14",bb_a78_11_14_start,0x8000},{"a78-12.15",bb_a78_12_15_start,0x8000},
        {"a78-13.16",bb_a78_13_16_start,0x8000},{"a78-14.17",bb_a78_14_17_start,0x8000},
        {"a78-15.30",bb_a78_15_30_start,0x8000},{"a78-16.31",bb_a78_16_31_start,0x8000},
        {"a78-17.32",bb_a78_17_32_start,0x8000},{"a78-18.33",bb_a78_18_33_start,0x8000},
        {"a78-19.34",bb_a78_19_34_start,0x8000},{"a78-20.35",bb_a78_20_35_start,0x8000}
    };
    std::vector<RomMemoryFile> v; v.reserve(sizeof(f)/sizeof(f[0]));
    for(std::size_t i=0;i<sizeof(f)/sizeof(f[0]);++i){ RomMemoryFile x={f[i].name,f[i].data,f[i].size}; v.push_back(x); }
    return romSet.loadMemory(v,"embedded://BubbleBobbleArcade",error);
}
}
