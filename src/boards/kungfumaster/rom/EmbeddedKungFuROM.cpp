#include "../../../runtime_rom.hpp"
#include <algorithm>
#include <iterator>
#define kfmrom_a_3e__bin_start (::arcade::runtime::begin("rom/a-3e-.bin"))
#define kfmrom_a_3e__bin_begin (::arcade::runtime::begin("rom/a-3e-.bin"))
#define kfmrom_a_3e__bin_end (::arcade::runtime::end("rom/a-3e-.bin"))
#define kfmrom_a_3f__bin_start (::arcade::runtime::begin("rom/a-3f-.bin"))
#define kfmrom_a_3f__bin_begin (::arcade::runtime::begin("rom/a-3f-.bin"))
#define kfmrom_a_3f__bin_end (::arcade::runtime::end("rom/a-3f-.bin"))
#define kfmrom_a_3h__bin_start (::arcade::runtime::begin("rom/a-3h-.bin"))
#define kfmrom_a_3h__bin_begin (::arcade::runtime::begin("rom/a-3h-.bin"))
#define kfmrom_a_3h__bin_end (::arcade::runtime::end("rom/a-3h-.bin"))
#define kfmrom_a_4d_c_bin_start (::arcade::runtime::begin("rom/a-4d-c.bin"))
#define kfmrom_a_4d_c_bin_begin (::arcade::runtime::begin("rom/a-4d-c.bin"))
#define kfmrom_a_4d_c_bin_end (::arcade::runtime::end("rom/a-4d-c.bin"))
#define kfmrom_a_4e_c_bin_start (::arcade::runtime::begin("rom/a-4e-c.bin"))
#define kfmrom_a_4e_c_bin_begin (::arcade::runtime::begin("rom/a-4e-c.bin"))
#define kfmrom_a_4e_c_bin_end (::arcade::runtime::end("rom/a-4e-c.bin"))
#define kfmrom_b_1l__bin_start (::arcade::runtime::begin("rom/b-1l-.bin"))
#define kfmrom_b_1l__bin_begin (::arcade::runtime::begin("rom/b-1l-.bin"))
#define kfmrom_b_1l__bin_end (::arcade::runtime::end("rom/b-1l-.bin"))
#define kfmrom_b_1m__bin_start (::arcade::runtime::begin("rom/b-1m-.bin"))
#define kfmrom_b_1m__bin_begin (::arcade::runtime::begin("rom/b-1m-.bin"))
#define kfmrom_b_1m__bin_end (::arcade::runtime::end("rom/b-1m-.bin"))
#define kfmrom_b_1n__bin_start (::arcade::runtime::begin("rom/b-1n-.bin"))
#define kfmrom_b_1n__bin_begin (::arcade::runtime::begin("rom/b-1n-.bin"))
#define kfmrom_b_1n__bin_end (::arcade::runtime::end("rom/b-1n-.bin"))
#define kfmrom_b_3m__bin_start (::arcade::runtime::begin("rom/b-3m-.bin"))
#define kfmrom_b_3m__bin_begin (::arcade::runtime::begin("rom/b-3m-.bin"))
#define kfmrom_b_3m__bin_end (::arcade::runtime::end("rom/b-3m-.bin"))
#define kfmrom_b_3n__bin_start (::arcade::runtime::begin("rom/b-3n-.bin"))
#define kfmrom_b_3n__bin_begin (::arcade::runtime::begin("rom/b-3n-.bin"))
#define kfmrom_b_3n__bin_end (::arcade::runtime::end("rom/b-3n-.bin"))
#define kfmrom_b_4a__bin_start (::arcade::runtime::begin("rom/b-4a-.bin"))
#define kfmrom_b_4a__bin_begin (::arcade::runtime::begin("rom/b-4a-.bin"))
#define kfmrom_b_4a__bin_end (::arcade::runtime::end("rom/b-4a-.bin"))
#define kfmrom_b_4c__bin_start (::arcade::runtime::begin("rom/b-4c-.bin"))
#define kfmrom_b_4c__bin_begin (::arcade::runtime::begin("rom/b-4c-.bin"))
#define kfmrom_b_4c__bin_end (::arcade::runtime::end("rom/b-4c-.bin"))
#define kfmrom_b_4d__bin_start (::arcade::runtime::begin("rom/b-4d-.bin"))
#define kfmrom_b_4d__bin_begin (::arcade::runtime::begin("rom/b-4d-.bin"))
#define kfmrom_b_4d__bin_end (::arcade::runtime::end("rom/b-4d-.bin"))
#define kfmrom_b_4e__bin_start (::arcade::runtime::begin("rom/b-4e-.bin"))
#define kfmrom_b_4e__bin_begin (::arcade::runtime::begin("rom/b-4e-.bin"))
#define kfmrom_b_4e__bin_end (::arcade::runtime::end("rom/b-4e-.bin"))
#define kfmrom_b_4f__bin_start (::arcade::runtime::begin("rom/b-4f-.bin"))
#define kfmrom_b_4f__bin_begin (::arcade::runtime::begin("rom/b-4f-.bin"))
#define kfmrom_b_4f__bin_end (::arcade::runtime::end("rom/b-4f-.bin"))
#define kfmrom_b_4h__bin_start (::arcade::runtime::begin("rom/b-4h-.bin"))
#define kfmrom_b_4h__bin_begin (::arcade::runtime::begin("rom/b-4h-.bin"))
#define kfmrom_b_4h__bin_end (::arcade::runtime::end("rom/b-4h-.bin"))
#define kfmrom_b_4k__bin_start (::arcade::runtime::begin("rom/b-4k-.bin"))
#define kfmrom_b_4k__bin_begin (::arcade::runtime::begin("rom/b-4k-.bin"))
#define kfmrom_b_4k__bin_end (::arcade::runtime::end("rom/b-4k-.bin"))
#define kfmrom_b_4l__bin_start (::arcade::runtime::begin("rom/b-4l-.bin"))
#define kfmrom_b_4l__bin_begin (::arcade::runtime::begin("rom/b-4l-.bin"))
#define kfmrom_b_4l__bin_end (::arcade::runtime::end("rom/b-4l-.bin"))
#define kfmrom_b_4m__bin_start (::arcade::runtime::begin("rom/b-4m-.bin"))
#define kfmrom_b_4m__bin_begin (::arcade::runtime::begin("rom/b-4m-.bin"))
#define kfmrom_b_4m__bin_end (::arcade::runtime::end("rom/b-4m-.bin"))
#define kfmrom_b_4n__bin_start (::arcade::runtime::begin("rom/b-4n-.bin"))
#define kfmrom_b_4n__bin_begin (::arcade::runtime::begin("rom/b-4n-.bin"))
#define kfmrom_b_4n__bin_end (::arcade::runtime::end("rom/b-4n-.bin"))
#define kfmrom_b_5f__bin_start (::arcade::runtime::begin("rom/b-5f-.bin"))
#define kfmrom_b_5f__bin_begin (::arcade::runtime::begin("rom/b-5f-.bin"))
#define kfmrom_b_5f__bin_end (::arcade::runtime::end("rom/b-5f-.bin"))
#define kfmrom_b_6f__bin_start (::arcade::runtime::begin("rom/b-6f-.bin"))
#define kfmrom_b_6f__bin_begin (::arcade::runtime::begin("rom/b-6f-.bin"))
#define kfmrom_b_6f__bin_end (::arcade::runtime::end("rom/b-6f-.bin"))
#define kfmrom_g_1f__bin_start (::arcade::runtime::begin("rom/g-1f-.bin"))
#define kfmrom_g_1f__bin_begin (::arcade::runtime::begin("rom/g-1f-.bin"))
#define kfmrom_g_1f__bin_end (::arcade::runtime::end("rom/g-1f-.bin"))
#define kfmrom_g_1h__bin_start (::arcade::runtime::begin("rom/g-1h-.bin"))
#define kfmrom_g_1h__bin_begin (::arcade::runtime::begin("rom/g-1h-.bin"))
#define kfmrom_g_1h__bin_end (::arcade::runtime::end("rom/g-1h-.bin"))
#define kfmrom_g_1j__bin_start (::arcade::runtime::begin("rom/g-1j-.bin"))
#define kfmrom_g_1j__bin_begin (::arcade::runtime::begin("rom/g-1j-.bin"))
#define kfmrom_g_1j__bin_end (::arcade::runtime::end("rom/g-1j-.bin"))
#define kfmrom_g_4c_a_bin_start (::arcade::runtime::begin("rom/g-4c-a.bin"))
#define kfmrom_g_4c_a_bin_begin (::arcade::runtime::begin("rom/g-4c-a.bin"))
#define kfmrom_g_4c_a_bin_end (::arcade::runtime::end("rom/g-4c-a.bin"))
#define kfmrom_g_4d_a_bin_start (::arcade::runtime::begin("rom/g-4d-a.bin"))
#define kfmrom_g_4d_a_bin_begin (::arcade::runtime::begin("rom/g-4d-a.bin"))
#define kfmrom_g_4d_a_bin_end (::arcade::runtime::end("rom/g-4d-a.bin"))
#define kfmrom_g_4e_a_bin_start (::arcade::runtime::begin("rom/g-4e-a.bin"))
#define kfmrom_g_4e_a_bin_begin (::arcade::runtime::begin("rom/g-4e-a.bin"))
#define kfmrom_g_4e_a_bin_end (::arcade::runtime::end("rom/g-4e-a.bin"))
#include "EmbeddedKungFuROM.h"
#include "RomSet.h"
#include <vector>

































namespace board_kungfumaster {
bool loadEmbeddedKungFuROM(RomSet& r,std::string& e){
 const RomMemoryFile f[]={
  {"a-3e-.bin",kfmrom_a_3e__bin_start,0x2000},
  {"a-3f-.bin",kfmrom_a_3f__bin_start,0x2000},
  {"a-3h-.bin",kfmrom_a_3h__bin_start,0x2000},
  {"a-4d-c.bin",kfmrom_a_4d_c_bin_start,0x4000},
  {"a-4e-c.bin",kfmrom_a_4e_c_bin_start,0x4000},
  {"b-1l-.bin",kfmrom_b_1l__bin_start,0x100},
  {"b-1m-.bin",kfmrom_b_1m__bin_start,0x100},
  {"b-1n-.bin",kfmrom_b_1n__bin_start,0x100},
  {"b-3m-.bin",kfmrom_b_3m__bin_start,0x2000},
  {"b-3n-.bin",kfmrom_b_3n__bin_start,0x2000},
  {"b-4a-.bin",kfmrom_b_4a__bin_start,0x2000},
  {"b-4c-.bin",kfmrom_b_4c__bin_start,0x2000},
  {"b-4d-.bin",kfmrom_b_4d__bin_start,0x2000},
  {"b-4e-.bin",kfmrom_b_4e__bin_start,0x2000},
  {"b-4f-.bin",kfmrom_b_4f__bin_start,0x2000},
  {"b-4h-.bin",kfmrom_b_4h__bin_start,0x2000},
  {"b-4k-.bin",kfmrom_b_4k__bin_start,0x2000},
  {"b-4l-.bin",kfmrom_b_4l__bin_start,0x2000},
  {"b-4m-.bin",kfmrom_b_4m__bin_start,0x2000},
  {"b-4n-.bin",kfmrom_b_4n__bin_start,0x2000},
  {"b-5f-.bin",kfmrom_b_5f__bin_start,0x20},
  {"b-6f-.bin",kfmrom_b_6f__bin_start,0x100},
  {"g-1f-.bin",kfmrom_g_1f__bin_start,0x100},
  {"g-1h-.bin",kfmrom_g_1h__bin_start,0x100},
  {"g-1j-.bin",kfmrom_g_1j__bin_start,0x100},
  {"g-4c-a.bin",kfmrom_g_4c_a_bin_start,0x2000},
  {"g-4d-a.bin",kfmrom_g_4d_a_bin_start,0x2000},
  {"g-4e-a.bin",kfmrom_g_4e_a_bin_start,0x2000},
 };
 return r.loadMemory(std::vector<RomMemoryFile>(f,f+sizeof(f)/sizeof(f[0])),"embedded://KungFuMasterArcade",e);
}
}
