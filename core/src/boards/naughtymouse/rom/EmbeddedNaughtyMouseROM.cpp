#include "../../../runtime_rom.hpp"
#include <algorithm>
#include <iterator>
#define nm_d7_start (::arcade::runtime::begin("rom/naumouse.d7"))
#define nm_d7_begin (::arcade::runtime::begin("rom/naumouse.d7"))
#define nm_d7_end (::arcade::runtime::end("rom/naumouse.d7"))
#define nm_d6_start (::arcade::runtime::begin("rom/naumouse.d6"))
#define nm_d6_begin (::arcade::runtime::begin("rom/naumouse.d6"))
#define nm_d6_end (::arcade::runtime::end("rom/naumouse.d6"))
#define nm_e7_start (::arcade::runtime::begin("rom/naumouse.e7"))
#define nm_e7_begin (::arcade::runtime::begin("rom/naumouse.e7"))
#define nm_e7_end (::arcade::runtime::end("rom/naumouse.e7"))
#define nm_e6_start (::arcade::runtime::begin("rom/naumouse.e6"))
#define nm_e6_begin (::arcade::runtime::begin("rom/naumouse.e6"))
#define nm_e6_end (::arcade::runtime::end("rom/naumouse.e6"))
#define nm_h7_start (::arcade::runtime::begin("rom/naumouse.h7"))
#define nm_h7_begin (::arcade::runtime::begin("rom/naumouse.h7"))
#define nm_h7_end (::arcade::runtime::end("rom/naumouse.h7"))
#define nm_h6_start (::arcade::runtime::begin("rom/naumouse.h6"))
#define nm_h6_begin (::arcade::runtime::begin("rom/naumouse.h6"))
#define nm_h6_end (::arcade::runtime::end("rom/naumouse.h6"))
#define nm_j7_start (::arcade::runtime::begin("rom/naumouse.j7"))
#define nm_j7_begin (::arcade::runtime::begin("rom/naumouse.j7"))
#define nm_j7_end (::arcade::runtime::end("rom/naumouse.j7"))
#define nm_j6_start (::arcade::runtime::begin("rom/naumouse.j6"))
#define nm_j6_begin (::arcade::runtime::begin("rom/naumouse.j6"))
#define nm_j6_end (::arcade::runtime::end("rom/naumouse.j6"))
#define nm_d5_start (::arcade::runtime::begin("rom/naumouse.d5"))
#define nm_d5_begin (::arcade::runtime::begin("rom/naumouse.d5"))
#define nm_d5_end (::arcade::runtime::end("rom/naumouse.d5"))
#define nm_h5_start (::arcade::runtime::begin("rom/naumouse.h5"))
#define nm_h5_begin (::arcade::runtime::begin("rom/naumouse.h5"))
#define nm_h5_end (::arcade::runtime::end("rom/naumouse.h5"))
#define nm_e5_start (::arcade::runtime::begin("rom/naumouse.e5"))
#define nm_e5_begin (::arcade::runtime::begin("rom/naumouse.e5"))
#define nm_e5_end (::arcade::runtime::end("rom/naumouse.e5"))
#define nm_j5_start (::arcade::runtime::begin("rom/naumouse.j5"))
#define nm_j5_begin (::arcade::runtime::begin("rom/naumouse.j5"))
#define nm_j5_end (::arcade::runtime::end("rom/naumouse.j5"))
#define nm_82s123_7f_start (::arcade::runtime::begin("rom/82s123.7f"))
#define nm_82s123_7f_begin (::arcade::runtime::begin("rom/82s123.7f"))
#define nm_82s123_7f_end (::arcade::runtime::end("rom/82s123.7f"))
#define nm_a4_start (::arcade::runtime::begin("rom/naumouse.a4"))
#define nm_a4_begin (::arcade::runtime::begin("rom/naumouse.a4"))
#define nm_a4_end (::arcade::runtime::end("rom/naumouse.a4"))
#define nm_82s126_1m_start (::arcade::runtime::begin("rom/82s126.1m"))
#define nm_82s126_1m_begin (::arcade::runtime::begin("rom/82s126.1m"))
#define nm_82s126_1m_end (::arcade::runtime::end("rom/82s126.1m"))
#define nm_82s126_3m_start (::arcade::runtime::begin("rom/82s126.3m"))
#define nm_82s126_3m_begin (::arcade::runtime::begin("rom/82s126.3m"))
#define nm_82s126_3m_end (::arcade::runtime::end("rom/82s126.3m"))
#include "EmbeddedNaughtyMouseROM.h"
#include "RomSet.h"
#include <vector>

// GNU assembler exports these symbols in the final executable. The ROM bytes
// remain external source files until build time and are never converted into
// generated C/C++ arrays.




















namespace board_naughtymouse {
namespace {
struct EmbeddedFile {
    const char* name;
    const unsigned char* data;
    std::size_t size;
};
}

bool loadEmbeddedNaughtyMouseROM(RomSet& romSet, std::string& error) {
    const EmbeddedFile files[] = {
        {"naumouse.d7", nm_d7_start, 0x0800},
        {"naumouse.d6", nm_d6_start, 0x0800},
        {"naumouse.e7", nm_e7_start, 0x0800},
        {"naumouse.e6", nm_e6_start, 0x0800},
        {"naumouse.h7", nm_h7_start, 0x0800},
        {"naumouse.h6", nm_h6_start, 0x0800},
        {"naumouse.j7", nm_j7_start, 0x0800},
        {"naumouse.j6", nm_j6_start, 0x0800},
        {"naumouse.d5", nm_d5_start, 0x0800},
        {"naumouse.h5", nm_h5_start, 0x0800},
        {"naumouse.e5", nm_e5_start, 0x0800},
        {"naumouse.j5", nm_j5_start, 0x0800},
        {"82s123.7f", nm_82s123_7f_start, 0x0020},
        {"naumouse.a4", nm_a4_start, 0x0100},
        {"82s126.1m", nm_82s126_1m_start, 0x0100},
        {"82s126.3m", nm_82s126_3m_start, 0x0100}
    };

    std::vector<RomMemoryFile> views;
    views.reserve(sizeof(files) / sizeof(files[0]));
    for (std::size_t i = 0; i < sizeof(files) / sizeof(files[0]); ++i) {
        RomMemoryFile view;
        view.name = files[i].name;
        view.data = files[i].data;
        view.size = files[i].size;
        views.push_back(view);
    }
    return romSet.loadMemory(views, "embedded://NaughtyMouseArcade", error);
}

} // namespace board_naughtymouse
