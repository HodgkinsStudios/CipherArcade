#include "../../../runtime_rom.hpp"
#include <algorithm>
#include <iterator>
#define rb_b22_01_2_start (::arcade::runtime::begin("rom/b22-01.2"))
#define rb_b22_01_2_begin (::arcade::runtime::begin("rom/b22-01.2"))
#define rb_b22_01_2_end (::arcade::runtime::end("rom/b22-01.2"))
#define rb_b22_02_5_start (::arcade::runtime::begin("rom/b22-02.5"))
#define rb_b22_02_5_begin (::arcade::runtime::begin("rom/b22-02.5"))
#define rb_b22_02_5_end (::arcade::runtime::end("rom/b22-02.5"))
#define rb_b22_03_23_start (::arcade::runtime::begin("rom/b22-03.23"))
#define rb_b22_03_23_begin (::arcade::runtime::begin("rom/b22-03.23"))
#define rb_b22_03_23_end (::arcade::runtime::end("rom/b22-03.23"))
#define rb_b22_04_24_start (::arcade::runtime::begin("rom/b22-04.24"))
#define rb_b22_04_24_begin (::arcade::runtime::begin("rom/b22-04.24"))
#define rb_b22_04_24_end (::arcade::runtime::end("rom/b22-04.24"))
#define rb_b22_08_1_21_start (::arcade::runtime::begin("rom/b22-08-1.21"))
#define rb_b22_08_1_21_begin (::arcade::runtime::begin("rom/b22-08-1.21"))
#define rb_b22_08_1_21_end (::arcade::runtime::end("rom/b22-08-1.21"))
#define rb_b22_09_1_22_start (::arcade::runtime::begin("rom/b22-09-1.22"))
#define rb_b22_09_1_22_begin (::arcade::runtime::begin("rom/b22-09-1.22"))
#define rb_b22_09_1_22_end (::arcade::runtime::end("rom/b22-09-1.22"))
#define rb_b22_10_1_19_start (::arcade::runtime::begin("rom/b22-10-1.19"))
#define rb_b22_10_1_19_begin (::arcade::runtime::begin("rom/b22-10-1.19"))
#define rb_b22_10_1_19_end (::arcade::runtime::end("rom/b22-10-1.19"))
#define rb_b22_11_1_20_start (::arcade::runtime::begin("rom/b22-11-1.20"))
#define rb_b22_11_1_20_begin (::arcade::runtime::begin("rom/b22-11-1.20"))
#define rb_b22_11_1_20_end (::arcade::runtime::end("rom/b22-11-1.20"))
#define rb_b22_12_7_start (::arcade::runtime::begin("rom/b22-12.7"))
#define rb_b22_12_7_begin (::arcade::runtime::begin("rom/b22-12.7"))
#define rb_b22_12_7_end (::arcade::runtime::end("rom/b22-12.7"))
#define rb_b22_13_6_start (::arcade::runtime::begin("rom/b22-13.6"))
#define rb_b22_13_6_begin (::arcade::runtime::begin("rom/b22-13.6"))
#define rb_b22_13_6_end (::arcade::runtime::end("rom/b22-13.6"))
#define rb_b22_14_43_start (::arcade::runtime::begin("rom/b22-14.43"))
#define rb_b22_14_43_begin (::arcade::runtime::begin("rom/b22-14.43"))
#define rb_b22_14_43_end (::arcade::runtime::end("rom/b22-14.43"))












/*
 * Rainbow Islands Arcade
 * Created by Jacob Hodgkins
 *
 * Metadata for ROM blobs emitted by EmbeddedRainbowROM.S.
 */
#include "EmbeddedRainbowROM.h"

namespace board_rainbowislands {


const EmbeddedRomFile* rainbowFiles(){const EmbeddedRomFile files_fresh[] = {
    {"b22-01.2",       rb_b22_01_2_start,      0x80000},
    {"b22-02.5",       rb_b22_02_5_start,      0x80000},
    {"b22-03.23",      rb_b22_03_23_start,     0x20000},
    {"b22-04.24",      rb_b22_04_24_start,     0x20000},
    {"b22-08-1.21",    rb_b22_08_1_21_start,   0x10000},
    {"b22-09-1.22",    rb_b22_09_1_22_start,   0x10000},
    {"b22-10-1.19",    rb_b22_10_1_19_start,   0x10000},
    {"b22-11-1.20",    rb_b22_11_1_20_start,   0x10000},
    {"b22-12.7",       rb_b22_12_7_start,      0x10000},
    {"b22-13.6",       rb_b22_13_6_start,      0x10000},
    {"b22-14.43",      rb_b22_14_43_start,      0x10000}
};
static thread_local EmbeddedRomFile files[sizeof(files_fresh)/sizeof(files_fresh[0])];
std::copy(std::begin(files_fresh),std::end(files_fresh),files);
return files;}
const std::size_t kEmbeddedRainbowFileCount = 11;
}
