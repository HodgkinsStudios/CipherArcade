#include "../../../runtime_rom.hpp"
#include <algorithm>
#include <iterator>
#define superpac_sp1_2_1c_start (::arcade::runtime::begin("rom/sp1-2.1c"))
#define superpac_sp1_2_1c_begin (::arcade::runtime::begin("rom/sp1-2.1c"))
#define superpac_sp1_2_1c_end (::arcade::runtime::end("rom/sp1-2.1c"))
#define superpac_sp1_1_1b_start (::arcade::runtime::begin("rom/sp1-1.1b"))
#define superpac_sp1_1_1b_begin (::arcade::runtime::begin("rom/sp1-1.1b"))
#define superpac_sp1_1_1b_end (::arcade::runtime::end("rom/sp1-1.1b"))
#define superpac_spc_3_1k_start (::arcade::runtime::begin("rom/spc-3.1k"))
#define superpac_spc_3_1k_begin (::arcade::runtime::begin("rom/spc-3.1k"))
#define superpac_spc_3_1k_end (::arcade::runtime::end("rom/spc-3.1k"))
#define superpac_sp1_6_3c_start (::arcade::runtime::begin("rom/sp1-6.3c"))
#define superpac_sp1_6_3c_begin (::arcade::runtime::begin("rom/sp1-6.3c"))
#define superpac_sp1_6_3c_end (::arcade::runtime::end("rom/sp1-6.3c"))
#define superpac_spv_2_3f_start (::arcade::runtime::begin("rom/spv-2.3f"))
#define superpac_spv_2_3f_begin (::arcade::runtime::begin("rom/spv-2.3f"))
#define superpac_spv_2_3f_end (::arcade::runtime::end("rom/spv-2.3f"))
#define superpac_4c_start (::arcade::runtime::begin("rom/superpac.4c"))
#define superpac_4c_begin (::arcade::runtime::begin("rom/superpac.4c"))
#define superpac_4c_end (::arcade::runtime::end("rom/superpac.4c"))
#define superpac_4e_start (::arcade::runtime::begin("rom/superpac.4e"))
#define superpac_4e_begin (::arcade::runtime::begin("rom/superpac.4e"))
#define superpac_4e_end (::arcade::runtime::end("rom/superpac.4e"))
#define superpac_3l_start (::arcade::runtime::begin("rom/superpac.3l"))
#define superpac_3l_begin (::arcade::runtime::begin("rom/superpac.3l"))
#define superpac_3l_end (::arcade::runtime::end("rom/superpac.3l"))
#define superpac_3m_start (::arcade::runtime::begin("rom/superpac.3m"))
#define superpac_3m_begin (::arcade::runtime::begin("rom/superpac.3m"))
#define superpac_3m_end (::arcade::runtime::end("rom/superpac.3m"))
// Created by Jacob Hodgkins
#include "EmbeddedSuperPacROM.h"
namespace {










}
namespace board_superpacman {
const EmbeddedRomFile* embeddedSuperPacFiles(std::size_t& count) {
#define R(sym,n,crc) {n,sym##_start,std::size_t(sym##_end-sym##_start),crc}
 const EmbeddedRomFile files_fresh[] = {
  R(superpac_sp1_2_1c,"sp1-2.1c",0x4bb33d9cu),
  R(superpac_sp1_1_1b,"sp1-1.1b",0x846fbb4au),
  R(superpac_spc_3_1k,"spc-3.1k",0x04445ddbu),
  R(superpac_sp1_6_3c,"sp1-6.3c",0x91c5935cu),
  R(superpac_spv_2_3f,"spv-2.3f",0x670a42f2u),
  R(superpac_4c,"superpac.4c",0x9ce22c46u),
  R(superpac_4e,"superpac.4e",0x1253c5c1u),
  R(superpac_3l,"superpac.3l",0xd4d7026fu),
  R(superpac_3m,"superpac.3m",0xad43688fu)
 };
static thread_local EmbeddedRomFile files[sizeof(files_fresh)/sizeof(files_fresh[0])];
std::copy(std::begin(files_fresh),std::end(files_fresh),files);
#undef R
 count=sizeof(files)/sizeof(files[0]);return files;
}
}
