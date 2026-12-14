#include "../../../runtime_rom.hpp"
#include <algorithm>
#include <iterator>
#define msrom_6e_start (::arcade::runtime::begin("rom/pacman.6e"))
#define msrom_6e_begin (::arcade::runtime::begin("rom/pacman.6e"))
#define msrom_6e_end (::arcade::runtime::end("rom/pacman.6e"))
#define msrom_6f_start (::arcade::runtime::begin("rom/pacman.6f"))
#define msrom_6f_begin (::arcade::runtime::begin("rom/pacman.6f"))
#define msrom_6f_end (::arcade::runtime::end("rom/pacman.6f"))
#define msrom_6h_start (::arcade::runtime::begin("rom/pacman.6h"))
#define msrom_6h_begin (::arcade::runtime::begin("rom/pacman.6h"))
#define msrom_6h_end (::arcade::runtime::end("rom/pacman.6h"))
#define msrom_6j_start (::arcade::runtime::begin("rom/pacman.6j"))
#define msrom_6j_begin (::arcade::runtime::begin("rom/pacman.6j"))
#define msrom_6j_end (::arcade::runtime::end("rom/pacman.6j"))
#define msrom_u5_start (::arcade::runtime::begin("rom/u5"))
#define msrom_u5_begin (::arcade::runtime::begin("rom/u5"))
#define msrom_u5_end (::arcade::runtime::end("rom/u5"))
#define msrom_u6_start (::arcade::runtime::begin("rom/u6"))
#define msrom_u6_begin (::arcade::runtime::begin("rom/u6"))
#define msrom_u6_end (::arcade::runtime::end("rom/u6"))
#define msrom_u7_start (::arcade::runtime::begin("rom/u7"))
#define msrom_u7_begin (::arcade::runtime::begin("rom/u7"))
#define msrom_u7_end (::arcade::runtime::end("rom/u7"))
#define msrom_5e_start (::arcade::runtime::begin("rom/5e"))
#define msrom_5e_begin (::arcade::runtime::begin("rom/5e"))
#define msrom_5e_end (::arcade::runtime::end("rom/5e"))
#define msrom_5f_start (::arcade::runtime::begin("rom/5f"))
#define msrom_5f_begin (::arcade::runtime::begin("rom/5f"))
#define msrom_5f_end (::arcade::runtime::end("rom/5f"))
#define msrom_82s123_7f_start (::arcade::runtime::begin("rom/82s123.7f"))
#define msrom_82s123_7f_begin (::arcade::runtime::begin("rom/82s123.7f"))
#define msrom_82s123_7f_end (::arcade::runtime::end("rom/82s123.7f"))
#define msrom_82s126_4a_start (::arcade::runtime::begin("rom/82s126.4a"))
#define msrom_82s126_4a_begin (::arcade::runtime::begin("rom/82s126.4a"))
#define msrom_82s126_4a_end (::arcade::runtime::end("rom/82s126.4a"))
#define msrom_82s126_1m_start (::arcade::runtime::begin("rom/82s126.1m"))
#define msrom_82s126_1m_begin (::arcade::runtime::begin("rom/82s126.1m"))
#define msrom_82s126_1m_end (::arcade::runtime::end("rom/82s126.1m"))
#define msrom_82s126_3m_start (::arcade::runtime::begin("rom/82s126.3m"))
#define msrom_82s126_3m_begin (::arcade::runtime::begin("rom/82s126.3m"))
#define msrom_82s126_3m_end (::arcade::runtime::end("rom/82s126.3m"))
#include "EmbeddedMsPacmanROM.h"
#include "RomSet.h"
#include <vector>


















namespace board_mspacman {
namespace {
struct EmbeddedFile {
    const char* name;
    const unsigned char* data;
    std::size_t size;
};
}

bool loadEmbeddedMsPacmanROM(RomSet& romSet, std::string& error) {
    const EmbeddedFile files[] = {
        {"pacman.6e", msrom_6e_start, 0x1000},
        {"pacman.6f", msrom_6f_start, 0x1000},
        {"pacman.6h", msrom_6h_start, 0x1000},
        {"pacman.6j", msrom_6j_start, 0x1000},
        {"u5", msrom_u5_start, 0x0800},
        {"u6", msrom_u6_start, 0x1000},
        {"u7", msrom_u7_start, 0x1000},
        {"5e", msrom_5e_start, 0x1000},
        {"5f", msrom_5f_start, 0x1000},
        {"82s123.7f", msrom_82s123_7f_start, 0x0020},
        {"82s126.4a", msrom_82s126_4a_start, 0x0100},
        {"82s126.1m", msrom_82s126_1m_start, 0x0100},
        {"82s126.3m", msrom_82s126_3m_start, 0x0100}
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
    return romSet.loadMemory(views, "embedded://MsPacmanArcade", error);
}

} // namespace board_mspacman
