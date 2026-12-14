#include "../../../runtime_rom.hpp"
#include <algorithm>
#include <iterator>
#define jr_8d_start (::arcade::runtime::begin("rom/jrp8d.8d"))
#define jr_8d_begin (::arcade::runtime::begin("rom/jrp8d.8d"))
#define jr_8d_end (::arcade::runtime::end("rom/jrp8d.8d"))
#define jr_8e_start (::arcade::runtime::begin("rom/jrp8e.8e"))
#define jr_8e_begin (::arcade::runtime::begin("rom/jrp8e.8e"))
#define jr_8e_end (::arcade::runtime::end("rom/jrp8e.8e"))
#define jr_8h_start (::arcade::runtime::begin("rom/jrp8h.8h"))
#define jr_8h_begin (::arcade::runtime::begin("rom/jrp8h.8h"))
#define jr_8h_end (::arcade::runtime::end("rom/jrp8h.8h"))
#define jr_8j_start (::arcade::runtime::begin("rom/jrp8j.8j"))
#define jr_8j_begin (::arcade::runtime::begin("rom/jrp8j.8j"))
#define jr_8j_end (::arcade::runtime::end("rom/jrp8j.8j"))
#define jr_8k_start (::arcade::runtime::begin("rom/jrp8k.8k"))
#define jr_8k_begin (::arcade::runtime::begin("rom/jrp8k.8k"))
#define jr_8k_end (::arcade::runtime::end("rom/jrp8k.8k"))
#define jr_2c_start (::arcade::runtime::begin("rom/jrp2c.2c"))
#define jr_2c_begin (::arcade::runtime::begin("rom/jrp2c.2c"))
#define jr_2c_end (::arcade::runtime::end("rom/jrp2c.2c"))
#define jr_2e_start (::arcade::runtime::begin("rom/jrp2e.2e"))
#define jr_2e_begin (::arcade::runtime::begin("rom/jrp2e.2e"))
#define jr_2e_end (::arcade::runtime::end("rom/jrp2e.2e"))
#define jr_axhd_start (::arcade::runtime::begin("rom/a290-27axv-axhd.9p"))
#define jr_axhd_begin (::arcade::runtime::begin("rom/a290-27axv-axhd.9p"))
#define jr_axhd_end (::arcade::runtime::end("rom/a290-27axv-axhd.9p"))
#define jr_bxhd_start (::arcade::runtime::begin("rom/a290-27axv-bxhd.9e"))
#define jr_bxhd_begin (::arcade::runtime::begin("rom/a290-27axv-bxhd.9e"))
#define jr_bxhd_end (::arcade::runtime::end("rom/a290-27axv-bxhd.9e"))
#define jr_cxhd_start (::arcade::runtime::begin("rom/a290-27axv-cxhd.9f"))
#define jr_cxhd_begin (::arcade::runtime::begin("rom/a290-27axv-cxhd.9f"))
#define jr_cxhd_end (::arcade::runtime::end("rom/a290-27axv-cxhd.9f"))
#define jr_dxhd_start (::arcade::runtime::begin("rom/a290-27axv-dxhd.7p"))
#define jr_dxhd_begin (::arcade::runtime::begin("rom/a290-27axv-dxhd.7p"))
#define jr_dxhd_end (::arcade::runtime::end("rom/a290-27axv-dxhd.7p"))
#define jr_exhd_start (::arcade::runtime::begin("rom/a290-27axv-exhd.5s"))
#define jr_exhd_begin (::arcade::runtime::begin("rom/a290-27axv-exhd.5s"))
#define jr_exhd_end (::arcade::runtime::end("rom/a290-27axv-exhd.5s"))
#include "EmbeddedPacmanROM.h"
#include "RomSet.h"
#include <vector>

















namespace board_jrpacman {
namespace {
struct EmbeddedFile { const char* name; const unsigned char* data; std::size_t size; };
}

bool loadEmbeddedPacmanROM(RomSet& romSet, std::string& error) {
    const EmbeddedFile files[] = {
        {"jrp8d.8d", jr_8d_start, 0x2000}, {"jrp8e.8e", jr_8e_start, 0x2000},
        {"jrp8h.8h", jr_8h_start, 0x2000}, {"jrp8j.8j", jr_8j_start, 0x2000},
        {"jrp8k.8k", jr_8k_start, 0x2000}, {"jrp2c.2c", jr_2c_start, 0x2000},
        {"jrp2e.2e", jr_2e_start, 0x2000},
        {"a290-27axv-axhd.9p", jr_axhd_start, 0x0100},
        {"a290-27axv-bxhd.9e", jr_bxhd_start, 0x0100},
        {"a290-27axv-cxhd.9f", jr_cxhd_start, 0x0100},
        {"a290-27axv-dxhd.7p", jr_dxhd_start, 0x0100},
        {"a290-27axv-exhd.5s", jr_exhd_start, 0x0100}
    };
    std::vector<RomMemoryFile> views;
    views.reserve(sizeof(files)/sizeof(files[0]));
    for (std::size_t i=0; i<sizeof(files)/sizeof(files[0]); ++i) {
        RomMemoryFile v = {files[i].name, files[i].data, files[i].size};
        views.push_back(v);
    }
    return romSet.loadMemory(views, "embedded://JrPacmanArcade", error);
}
}
