#include "../../../runtime_rom.hpp"
#include <algorithm>
#include <iterator>
#define missrom_820_start (::arcade::runtime::begin("rom/035820-02.h1"))
#define missrom_820_begin (::arcade::runtime::begin("rom/035820-02.h1"))
#define missrom_820_end (::arcade::runtime::end("rom/035820-02.h1"))
#define missrom_821_start (::arcade::runtime::begin("rom/035821-02.jk1"))
#define missrom_821_begin (::arcade::runtime::begin("rom/035821-02.jk1"))
#define missrom_821_end (::arcade::runtime::end("rom/035821-02.jk1"))
#define missrom_822_start (::arcade::runtime::begin("rom/035822-03e.kl1"))
#define missrom_822_begin (::arcade::runtime::begin("rom/035822-03e.kl1"))
#define missrom_822_end (::arcade::runtime::end("rom/035822-03e.kl1"))
#define missrom_823_start (::arcade::runtime::begin("rom/035823-02.ln1"))
#define missrom_823_begin (::arcade::runtime::begin("rom/035823-02.ln1"))
#define missrom_823_end (::arcade::runtime::end("rom/035823-02.ln1"))
#define missrom_824_start (::arcade::runtime::begin("rom/035824-02.np1"))
#define missrom_824_begin (::arcade::runtime::begin("rom/035824-02.np1"))
#define missrom_824_end (::arcade::runtime::end("rom/035824-02.np1"))
#define missrom_825_start (::arcade::runtime::begin("rom/035825-02.r1"))
#define missrom_825_begin (::arcade::runtime::begin("rom/035825-02.r1"))
#define missrom_825_end (::arcade::runtime::end("rom/035825-02.r1"))
#define missrom_prom_start (::arcade::runtime::begin("rom/035826-01.l6"))
#define missrom_prom_begin (::arcade::runtime::begin("rom/035826-01.l6"))
#define missrom_prom_end (::arcade::runtime::end("rom/035826-01.l6"))
#include "EmbeddedMissileROM.h"
#include <cstring>











namespace board_missilecommand {
bool loadEmbeddedMissileROM(std::array<u8,0x8000>& rom,std::array<u8,0x20>& prom,std::string& error) {
    rom.fill(0xff);
    std::memcpy(&rom[0x5000],missrom_820_start,0x800);
    std::memcpy(&rom[0x5800],missrom_821_start,0x800);
    std::memcpy(&rom[0x6000],missrom_822_start,0x800);
    std::memcpy(&rom[0x6800],missrom_823_start,0x800);
    std::memcpy(&rom[0x7000],missrom_824_start,0x800);
    std::memcpy(&rom[0x7800],missrom_825_start,0x800);
    std::memcpy(prom.data(),missrom_prom_start,0x20);
    error.clear(); return true;
}
}
