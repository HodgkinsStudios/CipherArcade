#include "../../../runtime_rom.hpp"
#include <algorithm>
#include <iterator>
#define mrdo_a4_01_start (::arcade::runtime::begin("rom/a4-01.bin"))
#define mrdo_a4_01_begin (::arcade::runtime::begin("rom/a4-01.bin"))
#define mrdo_a4_01_end (::arcade::runtime::end("rom/a4-01.bin"))
#define mrdo_c4_02_start (::arcade::runtime::begin("rom/c4-02.bin"))
#define mrdo_c4_02_begin (::arcade::runtime::begin("rom/c4-02.bin"))
#define mrdo_c4_02_end (::arcade::runtime::end("rom/c4-02.bin"))
#define mrdo_e4_03_start (::arcade::runtime::begin("rom/e4-03.bin"))
#define mrdo_e4_03_begin (::arcade::runtime::begin("rom/e4-03.bin"))
#define mrdo_e4_03_end (::arcade::runtime::end("rom/e4-03.bin"))
#define mrdo_f4_04_start (::arcade::runtime::begin("rom/f4-04.bin"))
#define mrdo_f4_04_begin (::arcade::runtime::begin("rom/f4-04.bin"))
#define mrdo_f4_04_end (::arcade::runtime::end("rom/f4-04.bin"))
#define mrdo_s8_09_start (::arcade::runtime::begin("rom/s8-09.bin"))
#define mrdo_s8_09_begin (::arcade::runtime::begin("rom/s8-09.bin"))
#define mrdo_s8_09_end (::arcade::runtime::end("rom/s8-09.bin"))
#define mrdo_u8_10_start (::arcade::runtime::begin("rom/u8-10.bin"))
#define mrdo_u8_10_begin (::arcade::runtime::begin("rom/u8-10.bin"))
#define mrdo_u8_10_end (::arcade::runtime::end("rom/u8-10.bin"))
#define mrdo_r8_08_start (::arcade::runtime::begin("rom/r8-08.bin"))
#define mrdo_r8_08_begin (::arcade::runtime::begin("rom/r8-08.bin"))
#define mrdo_r8_08_end (::arcade::runtime::end("rom/r8-08.bin"))
#define mrdo_n8_07_start (::arcade::runtime::begin("rom/n8-07.bin"))
#define mrdo_n8_07_begin (::arcade::runtime::begin("rom/n8-07.bin"))
#define mrdo_n8_07_end (::arcade::runtime::end("rom/n8-07.bin"))
#define mrdo_h5_05_start (::arcade::runtime::begin("rom/h5-05.bin"))
#define mrdo_h5_05_begin (::arcade::runtime::begin("rom/h5-05.bin"))
#define mrdo_h5_05_end (::arcade::runtime::end("rom/h5-05.bin"))
#define mrdo_k5_06_start (::arcade::runtime::begin("rom/k5-06.bin"))
#define mrdo_k5_06_begin (::arcade::runtime::begin("rom/k5-06.bin"))
#define mrdo_k5_06_end (::arcade::runtime::end("rom/k5-06.bin"))
#define mrdo_u02_2_start (::arcade::runtime::begin("rom/u02--2.bin"))
#define mrdo_u02_2_begin (::arcade::runtime::begin("rom/u02--2.bin"))
#define mrdo_u02_2_end (::arcade::runtime::end("rom/u02--2.bin"))
#define mrdo_t02_3_start (::arcade::runtime::begin("rom/t02--3.bin"))
#define mrdo_t02_3_begin (::arcade::runtime::begin("rom/t02--3.bin"))
#define mrdo_t02_3_end (::arcade::runtime::end("rom/t02--3.bin"))
#define mrdo_f10_1_start (::arcade::runtime::begin("rom/f10--1.bin"))
#define mrdo_f10_1_begin (::arcade::runtime::begin("rom/f10--1.bin"))
#define mrdo_f10_1_end (::arcade::runtime::end("rom/f10--1.bin"))
#define mrdo_j10_4_start (::arcade::runtime::begin("rom/j10--4.bin"))
#define mrdo_j10_4_begin (::arcade::runtime::begin("rom/j10--4.bin"))
#define mrdo_j10_4_end (::arcade::runtime::end("rom/j10--4.bin"))
#include "EmbeddedMrDoROM.h"
#include "RomSet.h"
#include <vector>


















namespace board_mrdo {

bool loadEmbeddedMrDoROM(RomSet& romSet, std::string& error) {
    const RomMemoryFile files[] = {
        {"a4-01.bin",mrdo_a4_01_start,0x2000},{"c4-02.bin",mrdo_c4_02_start,0x2000},
        {"e4-03.bin",mrdo_e4_03_start,0x2000},{"f4-04.bin",mrdo_f4_04_start,0x2000},
        {"s8-09.bin",mrdo_s8_09_start,0x1000},{"u8-10.bin",mrdo_u8_10_start,0x1000},
        {"r8-08.bin",mrdo_r8_08_start,0x1000},{"n8-07.bin",mrdo_n8_07_start,0x1000},
        {"h5-05.bin",mrdo_h5_05_start,0x1000},{"k5-06.bin",mrdo_k5_06_start,0x1000},
        {"u02--2.bin",mrdo_u02_2_start,0x20},{"t02--3.bin",mrdo_t02_3_start,0x20},
        {"f10--1.bin",mrdo_f10_1_start,0x20},{"j10--4.bin",mrdo_j10_4_start,0x20}
    };
    std::vector<RomMemoryFile> v(files, files + sizeof(files)/sizeof(files[0]));
    return romSet.loadMemory(v,"embedded://MrDoArcade",error);
}

} // namespace board_mrdo
