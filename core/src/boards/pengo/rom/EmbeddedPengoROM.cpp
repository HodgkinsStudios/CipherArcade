#include "../../../runtime_rom.hpp"
#include <algorithm>
#include <iterator>
#define pengorom_ep1689c_8_start (::arcade::runtime::begin("rom/ep1689c.8"))
#define pengorom_ep1689c_8_begin (::arcade::runtime::begin("rom/ep1689c.8"))
#define pengorom_ep1689c_8_end (::arcade::runtime::end("rom/ep1689c.8"))
#define pengorom_ep1690b_7_start (::arcade::runtime::begin("rom/ep1690b.7"))
#define pengorom_ep1690b_7_begin (::arcade::runtime::begin("rom/ep1690b.7"))
#define pengorom_ep1690b_7_end (::arcade::runtime::end("rom/ep1690b.7"))
#define pengorom_ep1691b_15_start (::arcade::runtime::begin("rom/ep1691b.15"))
#define pengorom_ep1691b_15_begin (::arcade::runtime::begin("rom/ep1691b.15"))
#define pengorom_ep1691b_15_end (::arcade::runtime::end("rom/ep1691b.15"))
#define pengorom_ep1692b_14_start (::arcade::runtime::begin("rom/ep1692b.14"))
#define pengorom_ep1692b_14_begin (::arcade::runtime::begin("rom/ep1692b.14"))
#define pengorom_ep1692b_14_end (::arcade::runtime::end("rom/ep1692b.14"))
#define pengorom_ep1693b_21_start (::arcade::runtime::begin("rom/ep1693b.21"))
#define pengorom_ep1693b_21_begin (::arcade::runtime::begin("rom/ep1693b.21"))
#define pengorom_ep1693b_21_end (::arcade::runtime::end("rom/ep1693b.21"))
#define pengorom_ep1694b_20_start (::arcade::runtime::begin("rom/ep1694b.20"))
#define pengorom_ep1694b_20_begin (::arcade::runtime::begin("rom/ep1694b.20"))
#define pengorom_ep1694b_20_end (::arcade::runtime::end("rom/ep1694b.20"))
#define pengorom_ep5118b_32_start (::arcade::runtime::begin("rom/ep5118b.32"))
#define pengorom_ep5118b_32_begin (::arcade::runtime::begin("rom/ep5118b.32"))
#define pengorom_ep5118b_32_end (::arcade::runtime::end("rom/ep5118b.32"))
#define pengorom_ep5119c_31_start (::arcade::runtime::begin("rom/ep5119c.31"))
#define pengorom_ep5119c_31_begin (::arcade::runtime::begin("rom/ep5119c.31"))
#define pengorom_ep5119c_31_end (::arcade::runtime::end("rom/ep5119c.31"))
#define pengorom_ep1640_92_start (::arcade::runtime::begin("rom/ep1640.92"))
#define pengorom_ep1640_92_begin (::arcade::runtime::begin("rom/ep1640.92"))
#define pengorom_ep1640_92_end (::arcade::runtime::end("rom/ep1640.92"))
#define pengorom_ep1695_105_start (::arcade::runtime::begin("rom/ep1695.105"))
#define pengorom_ep1695_105_begin (::arcade::runtime::begin("rom/ep1695.105"))
#define pengorom_ep1695_105_end (::arcade::runtime::end("rom/ep1695.105"))
#define pengorom_pr1633_78_start (::arcade::runtime::begin("rom/pr1633.78"))
#define pengorom_pr1633_78_begin (::arcade::runtime::begin("rom/pr1633.78"))
#define pengorom_pr1633_78_end (::arcade::runtime::end("rom/pr1633.78"))
#define pengorom_pr1634_88_start (::arcade::runtime::begin("rom/pr1634.88"))
#define pengorom_pr1634_88_begin (::arcade::runtime::begin("rom/pr1634.88"))
#define pengorom_pr1634_88_end (::arcade::runtime::end("rom/pr1634.88"))
#define pengorom_pr1635_51_start (::arcade::runtime::begin("rom/pr1635.51"))
#define pengorom_pr1635_51_begin (::arcade::runtime::begin("rom/pr1635.51"))
#define pengorom_pr1635_51_end (::arcade::runtime::end("rom/pr1635.51"))
#define pengorom_pr1636_70_start (::arcade::runtime::begin("rom/pr1636.70"))
#define pengorom_pr1636_70_begin (::arcade::runtime::begin("rom/pr1636.70"))
#define pengorom_pr1636_70_end (::arcade::runtime::end("rom/pr1636.70"))
#include "EmbeddedPengoROM.h"
#include "RomSet.h"
#include <vector>


















namespace board_pengo {
namespace { struct EmbeddedFile { const char* name; const unsigned char* data; std::size_t size; }; }

bool loadEmbeddedPengoROM(RomSet& romSet, std::string& error) {
    const EmbeddedFile files[] = {
        {"ep1689c.8", pengorom_ep1689c_8_start, 0x1000},
        {"ep1690b.7", pengorom_ep1690b_7_start, 0x1000},
        {"ep1691b.15", pengorom_ep1691b_15_start, 0x1000},
        {"ep1692b.14", pengorom_ep1692b_14_start, 0x1000},
        {"ep1693b.21", pengorom_ep1693b_21_start, 0x1000},
        {"ep1694b.20", pengorom_ep1694b_20_start, 0x1000},
        {"ep5118b.32", pengorom_ep5118b_32_start, 0x1000},
        {"ep5119c.31", pengorom_ep5119c_31_start, 0x1000},
        {"ep1640.92", pengorom_ep1640_92_start, 0x2000},
        {"ep1695.105", pengorom_ep1695_105_start, 0x2000},
        {"pr1633.78", pengorom_pr1633_78_start, 0x0020},
        {"pr1634.88", pengorom_pr1634_88_start, 0x0400},
        {"pr1635.51", pengorom_pr1635_51_start, 0x0100},
        {"pr1636.70", pengorom_pr1636_70_start, 0x0100}
    };
    std::vector<RomMemoryFile> views;
    views.reserve(sizeof(files)/sizeof(files[0]));
    for (std::size_t i=0;i<sizeof(files)/sizeof(files[0]);++i)
        views.push_back(RomMemoryFile{files[i].name, files[i].data, files[i].size});
    return romSet.loadMemory(views, "embedded://PengoArcade", error);
}
} // namespace board_pengo
