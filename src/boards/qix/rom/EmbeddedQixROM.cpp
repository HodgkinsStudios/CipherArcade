#include "../../../runtime_rom.hpp"
#include <algorithm>
#include <iterator>
#define chip_0_start (::arcade::runtime::begin("rom/qq12_rev2.u12"))
#define chip_0_begin (::arcade::runtime::begin("rom/qq12_rev2.u12"))
#define chip_0_end (::arcade::runtime::end("rom/qq12_rev2.u12"))
#define chip_1_start (::arcade::runtime::begin("rom/qq13_rev2.u13"))
#define chip_1_begin (::arcade::runtime::begin("rom/qq13_rev2.u13"))
#define chip_1_end (::arcade::runtime::end("rom/qq13_rev2.u13"))
#define chip_2_start (::arcade::runtime::begin("rom/qq14_rev2.u14"))
#define chip_2_begin (::arcade::runtime::begin("rom/qq14_rev2.u14"))
#define chip_2_end (::arcade::runtime::end("rom/qq14_rev2.u14"))
#define chip_3_start (::arcade::runtime::begin("rom/qq15_rev2.u15"))
#define chip_3_begin (::arcade::runtime::begin("rom/qq15_rev2.u15"))
#define chip_3_end (::arcade::runtime::end("rom/qq15_rev2.u15"))
#define chip_4_start (::arcade::runtime::begin("rom/qq16_rev2.u16"))
#define chip_4_begin (::arcade::runtime::begin("rom/qq16_rev2.u16"))
#define chip_4_end (::arcade::runtime::end("rom/qq16_rev2.u16"))
#define chip_5_start (::arcade::runtime::begin("rom/qq17_rev2.u17"))
#define chip_5_begin (::arcade::runtime::begin("rom/qq17_rev2.u17"))
#define chip_5_end (::arcade::runtime::end("rom/qq17_rev2.u17"))
#define chip_6_start (::arcade::runtime::begin("rom/qq18_rev2.u18"))
#define chip_6_begin (::arcade::runtime::begin("rom/qq18_rev2.u18"))
#define chip_6_end (::arcade::runtime::end("rom/qq18_rev2.u18"))
#define chip_7_start (::arcade::runtime::begin("rom/qq19_rev2.u19"))
#define chip_7_begin (::arcade::runtime::begin("rom/qq19_rev2.u19"))
#define chip_7_end (::arcade::runtime::end("rom/qq19_rev2.u19"))
#define chip_8_start (::arcade::runtime::begin("rom/qq4_rev2.u4"))
#define chip_8_begin (::arcade::runtime::begin("rom/qq4_rev2.u4"))
#define chip_8_end (::arcade::runtime::end("rom/qq4_rev2.u4"))
#define chip_9_start (::arcade::runtime::begin("rom/qq5_rev2.u5"))
#define chip_9_begin (::arcade::runtime::begin("rom/qq5_rev2.u5"))
#define chip_9_end (::arcade::runtime::end("rom/qq5_rev2.u5"))
#define chip_10_start (::arcade::runtime::begin("rom/qq6_rev2.u6"))
#define chip_10_begin (::arcade::runtime::begin("rom/qq6_rev2.u6"))
#define chip_10_end (::arcade::runtime::end("rom/qq6_rev2.u6"))
#define chip_11_start (::arcade::runtime::begin("rom/qq7_rev2.u7"))
#define chip_11_begin (::arcade::runtime::begin("rom/qq7_rev2.u7"))
#define chip_11_end (::arcade::runtime::end("rom/qq7_rev2.u7"))
#define chip_12_start (::arcade::runtime::begin("rom/qq8_rev2.u8"))
#define chip_12_begin (::arcade::runtime::begin("rom/qq8_rev2.u8"))
#define chip_12_end (::arcade::runtime::end("rom/qq8_rev2.u8"))
#define chip_13_start (::arcade::runtime::begin("rom/qq9_rev2.u9"))
#define chip_13_begin (::arcade::runtime::begin("rom/qq9_rev2.u9"))
#define chip_13_end (::arcade::runtime::end("rom/qq9_rev2.u9"))
#define chip_14_start (::arcade::runtime::begin("rom/qq10_rev2.u10"))
#define chip_14_begin (::arcade::runtime::begin("rom/qq10_rev2.u10"))
#define chip_14_end (::arcade::runtime::end("rom/qq10_rev2.u10"))
#define chip_15_start (::arcade::runtime::begin("rom/qq27.u27"))
#define chip_15_begin (::arcade::runtime::begin("rom/qq27.u27"))
#define chip_15_end (::arcade::runtime::end("rom/qq27.u27"))

















#include "EmbeddedQixROM.h"
namespace board_qix {
const EmbeddedRomFile* embeddedQixRoms(std::size_t& count){const EmbeddedRomFile files_fresh[]={{"qq12_rev2.u12",chip_0_start,2048},{"qq13_rev2.u13",chip_1_start,2048},{"qq14_rev2.u14",chip_2_start,2048},{"qq15_rev2.u15",chip_3_start,2048},{"qq16_rev2.u16",chip_4_start,2048},{"qq17_rev2.u17",chip_5_start,2048},{"qq18_rev2.u18",chip_6_start,2048},{"qq19_rev2.u19",chip_7_start,2048},{"qq4_rev2.u4",chip_8_start,2048},{"qq5_rev2.u5",chip_9_start,2048},{"qq6_rev2.u6",chip_10_start,2048},{"qq7_rev2.u7",chip_11_start,2048},{"qq8_rev2.u8",chip_12_start,2048},{"qq9_rev2.u9",chip_13_start,2048},{"qq10_rev2.u10",chip_14_start,2048},{"qq27.u27",chip_15_start,2048}};
static thread_local EmbeddedRomFile files[sizeof(files_fresh)/sizeof(files_fresh[0])];
std::copy(std::begin(files_fresh),std::end(files_fresh),files);count=sizeof(files)/sizeof(files[0]);return files;}
}
