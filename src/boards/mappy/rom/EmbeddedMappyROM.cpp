#include "../../../runtime_rom.hpp"
#include <algorithm>
#include <iterator>
#define mappy_mpx_3_1d_start (::arcade::runtime::begin("rom/mpx_3.1d"))
#define mappy_mpx_3_1d_begin (::arcade::runtime::begin("rom/mpx_3.1d"))
#define mappy_mpx_3_1d_end (::arcade::runtime::end("rom/mpx_3.1d"))
#define mappy_mp1_2_1c_start (::arcade::runtime::begin("rom/mp1_2.1c"))
#define mappy_mp1_2_1c_begin (::arcade::runtime::begin("rom/mp1_2.1c"))
#define mappy_mp1_2_1c_end (::arcade::runtime::end("rom/mp1_2.1c"))
#define mappy_mpx_1_1b_start (::arcade::runtime::begin("rom/mpx_1.1b"))
#define mappy_mpx_1_1b_begin (::arcade::runtime::begin("rom/mpx_1.1b"))
#define mappy_mpx_1_1b_end (::arcade::runtime::end("rom/mpx_1.1b"))
#define mappy_mp1_4_1k_start (::arcade::runtime::begin("rom/mp1_4.1k"))
#define mappy_mp1_4_1k_begin (::arcade::runtime::begin("rom/mp1_4.1k"))
#define mappy_mp1_4_1k_end (::arcade::runtime::end("rom/mp1_4.1k"))
#define mappy_mp1_5_3b_start (::arcade::runtime::begin("rom/mp1_5.3b"))
#define mappy_mp1_5_3b_begin (::arcade::runtime::begin("rom/mp1_5.3b"))
#define mappy_mp1_5_3b_end (::arcade::runtime::end("rom/mp1_5.3b"))
#define mappy_mp1_6_3m_start (::arcade::runtime::begin("rom/mp1_6.3m"))
#define mappy_mp1_6_3m_begin (::arcade::runtime::begin("rom/mp1_6.3m"))
#define mappy_mp1_6_3m_end (::arcade::runtime::end("rom/mp1_6.3m"))
#define mappy_mp1_7_3n_start (::arcade::runtime::begin("rom/mp1_7.3n"))
#define mappy_mp1_7_3n_begin (::arcade::runtime::begin("rom/mp1_7.3n"))
#define mappy_mp1_7_3n_end (::arcade::runtime::end("rom/mp1_7.3n"))
#define mappy_mp1_5_5b_start (::arcade::runtime::begin("rom/mp1-5.5b"))
#define mappy_mp1_5_5b_begin (::arcade::runtime::begin("rom/mp1-5.5b"))
#define mappy_mp1_5_5b_end (::arcade::runtime::end("rom/mp1-5.5b"))
#define mappy_mp1_6_4c_start (::arcade::runtime::begin("rom/mp1-6.4c"))
#define mappy_mp1_6_4c_begin (::arcade::runtime::begin("rom/mp1-6.4c"))
#define mappy_mp1_6_4c_end (::arcade::runtime::end("rom/mp1-6.4c"))
#define mappy_mp1_7_5k_start (::arcade::runtime::begin("rom/mp1-7.5k"))
#define mappy_mp1_7_5k_begin (::arcade::runtime::begin("rom/mp1-7.5k"))
#define mappy_mp1_7_5k_end (::arcade::runtime::end("rom/mp1-7.5k"))
#define mappy_mp1_3_3m_start (::arcade::runtime::begin("rom/mp1-3.3m"))
#define mappy_mp1_3_3m_begin (::arcade::runtime::begin("rom/mp1-3.3m"))
#define mappy_mp1_3_3m_end (::arcade::runtime::end("rom/mp1-3.3m"))
// Created by Jacob Hodgkins
#include "EmbeddedMappyROM.h"
namespace {












}
namespace board_mappy {
const EmbeddedRomFile* embeddedMappyFiles(std::size_t& count) {
#define R(sym,n,crc) {n,sym##_start,std::size_t(sym##_end-sym##_start),crc}
    const EmbeddedRomFile files_fresh[] = {
        R(mappy_mpx_3_1d,"mpx_3.1d",0x52e6c708u), R(mappy_mp1_2_1c,"mp1_2.1c",0xa958a61cu),
        R(mappy_mpx_1_1b,"mpx_1.1b",0x203766d4u), R(mappy_mp1_4_1k,"mp1_4.1k",0x8182dd5bu),
        R(mappy_mp1_5_3b,"mp1_5.3b",0x16498b9fu), R(mappy_mp1_6_3m,"mp1_6.3m",0xf2d9647au),
        R(mappy_mp1_7_3n,"mp1_7.3n",0x757cf2b6u), R(mappy_mp1_5_5b,"mp1-5.5b",0x56531268u),
        R(mappy_mp1_6_4c,"mp1-6.4c",0x50765082u), R(mappy_mp1_7_5k,"mp1-7.5k",0x5396bd78u),
        R(mappy_mp1_3_3m,"mp1-3.3m",0x16a9166au)
    };
static thread_local EmbeddedRomFile files[sizeof(files_fresh)/sizeof(files_fresh[0])];
std::copy(std::begin(files_fresh),std::end(files_fresh),files);
#undef R
    count = sizeof(files)/sizeof(files[0]); return files;
}
}
