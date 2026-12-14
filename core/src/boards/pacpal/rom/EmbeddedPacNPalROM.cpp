#include "../../../runtime_rom.hpp"
#include <algorithm>
#include <iterator>
#define pacnpal_pap1_3b_1d_start (::arcade::runtime::begin("rom/pap1-3b.1d"))
#define pacnpal_pap1_3b_1d_begin (::arcade::runtime::begin("rom/pap1-3b.1d"))
#define pacnpal_pap1_3b_1d_end (::arcade::runtime::end("rom/pap1-3b.1d"))
#define pacnpal_pap1_2b_1c_start (::arcade::runtime::begin("rom/pap1-2b.1c"))
#define pacnpal_pap1_2b_1c_begin (::arcade::runtime::begin("rom/pap1-2b.1c"))
#define pacnpal_pap1_2b_1c_end (::arcade::runtime::end("rom/pap1-2b.1c"))
#define pacnpal_pap3_1_1b_start (::arcade::runtime::begin("rom/pap3-1.1b"))
#define pacnpal_pap3_1_1b_begin (::arcade::runtime::begin("rom/pap3-1.1b"))
#define pacnpal_pap3_1_1b_end (::arcade::runtime::end("rom/pap3-1.1b"))
#define pacnpal_pap1_4_1k_start (::arcade::runtime::begin("rom/pap1-4.1k"))
#define pacnpal_pap1_4_1k_begin (::arcade::runtime::begin("rom/pap1-4.1k"))
#define pacnpal_pap1_4_1k_end (::arcade::runtime::end("rom/pap1-4.1k"))
#define pacnpal_pap1_6_3c_start (::arcade::runtime::begin("rom/pap1-6.3c"))
#define pacnpal_pap1_6_3c_begin (::arcade::runtime::begin("rom/pap1-6.3c"))
#define pacnpal_pap1_6_3c_end (::arcade::runtime::end("rom/pap1-6.3c"))
#define pacnpal_pap1_5_3f_start (::arcade::runtime::begin("rom/pap1-5.3f"))
#define pacnpal_pap1_5_3f_begin (::arcade::runtime::begin("rom/pap1-5.3f"))
#define pacnpal_pap1_5_3f_end (::arcade::runtime::end("rom/pap1-5.3f"))
#define pacnpal_pap1_6_4c_start (::arcade::runtime::begin("rom/pap1-6.4c"))
#define pacnpal_pap1_6_4c_begin (::arcade::runtime::begin("rom/pap1-6.4c"))
#define pacnpal_pap1_6_4c_end (::arcade::runtime::end("rom/pap1-6.4c"))
#define pacnpal_pap1_5_4e_start (::arcade::runtime::begin("rom/pap1-5.4e"))
#define pacnpal_pap1_5_4e_begin (::arcade::runtime::begin("rom/pap1-5.4e"))
#define pacnpal_pap1_5_4e_end (::arcade::runtime::end("rom/pap1-5.4e"))
#define pacnpal_pap1_4_3l_start (::arcade::runtime::begin("rom/pap1-4.3l"))
#define pacnpal_pap1_4_3l_begin (::arcade::runtime::begin("rom/pap1-4.3l"))
#define pacnpal_pap1_4_3l_end (::arcade::runtime::end("rom/pap1-4.3l"))
#define pacnpal_pap1_3_3m_start (::arcade::runtime::begin("rom/pap1-3.3m"))
#define pacnpal_pap1_3_3m_begin (::arcade::runtime::begin("rom/pap1-3.3m"))
#define pacnpal_pap1_3_3m_end (::arcade::runtime::end("rom/pap1-3.3m"))
// Created by Jacob Hodgkins
#include "EmbeddedPacNPalROM.h"
namespace {











}
namespace board_pacpal {
const EmbeddedRomFile* embeddedPacNPalFiles(std::size_t& count) {
#define R(sym,n,crc) {n,sym##_start,std::size_t(sym##_end-sym##_start),crc}
 const EmbeddedRomFile files_fresh[] = {
  R(pacnpal_pap1_3b_1d,"pap1-3b.1d",0xed64a565u),
  R(pacnpal_pap1_2b_1c,"pap1-2b.1c",0x15308bcfu),
  R(pacnpal_pap3_1_1b,"pap3-1.1b",0x3cac401cu),
  R(pacnpal_pap1_4_1k,"pap1-4.1k",0x330e20deu),
  R(pacnpal_pap1_6_3c,"pap1-6.3c",0xa36b96cbu),
  R(pacnpal_pap1_5_3f,"pap1-5.3f",0xfb6f56e3u),
  R(pacnpal_pap1_6_4c,"pap1-6.4c",0x52634b41u),
  R(pacnpal_pap1_5_4e,"pap1-5.4e",0xac46203cu),
  R(pacnpal_pap1_4_3l,"pap1-4.3l",0x686bde84u),
  R(pacnpal_pap1_3_3m,"pap1-3.3m",0x94782db5u)
 };
static thread_local EmbeddedRomFile files[sizeof(files_fresh)/sizeof(files_fresh[0])];
std::copy(std::begin(files_fresh),std::end(files_fresh),files);
#undef R
 count=sizeof(files)/sizeof(files[0]);return files;
}
}
