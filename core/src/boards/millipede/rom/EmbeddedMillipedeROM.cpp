#include "../../../runtime_rom.hpp"
#include <algorithm>
#include <iterator>
#define mill_104_start (::arcade::runtime::begin("rom/136013-104.1mn"))
#define mill_104_begin (::arcade::runtime::begin("rom/136013-104.1mn"))
#define mill_104_end (::arcade::runtime::end("rom/136013-104.1mn"))
#define mill_103_start (::arcade::runtime::begin("rom/136013-103.1l"))
#define mill_103_begin (::arcade::runtime::begin("rom/136013-103.1l"))
#define mill_103_end (::arcade::runtime::end("rom/136013-103.1l"))
#define mill_102_start (::arcade::runtime::begin("rom/136013-102.1jk"))
#define mill_102_begin (::arcade::runtime::begin("rom/136013-102.1jk"))
#define mill_102_end (::arcade::runtime::end("rom/136013-102.1jk"))
#define mill_101_start (::arcade::runtime::begin("rom/136013-101.1h"))
#define mill_101_begin (::arcade::runtime::begin("rom/136013-101.1h"))
#define mill_101_end (::arcade::runtime::end("rom/136013-101.1h"))
#define mill_107_start (::arcade::runtime::begin("rom/136013-107.5r"))
#define mill_107_begin (::arcade::runtime::begin("rom/136013-107.5r"))
#define mill_107_end (::arcade::runtime::end("rom/136013-107.5r"))
#define mill_106_start (::arcade::runtime::begin("rom/136013-106.5p"))
#define mill_106_begin (::arcade::runtime::begin("rom/136013-106.5p"))
#define mill_106_end (::arcade::runtime::end("rom/136013-106.5p"))
#define mill_sync_start (::arcade::runtime::begin("rom/136001-213.7e"))
#define mill_sync_begin (::arcade::runtime::begin("rom/136001-213.7e"))
#define mill_sync_end (::arcade::runtime::end("rom/136001-213.7e"))
// Created by Jacob Hodgkins
#include "EmbeddedMillipedeROM.h"
#include <vector>

namespace board_millipede {









static RomMemoryFile f(const char* name,const unsigned char* b,const unsigned char* e){RomMemoryFile r={name,b,static_cast<std::size_t>(e-b)};return r;}
bool loadEmbeddedMillipedeROM(RomSet& set,std::string& error){
    std::vector<RomMemoryFile> v;
    v.push_back(f("136013-104.1mn",mill_104_start,mill_104_end));v.push_back(f("136013-103.1l",mill_103_start,mill_103_end));
    v.push_back(f("136013-102.1jk",mill_102_start,mill_102_end));v.push_back(f("136013-101.1h",mill_101_start,mill_101_end));
    v.push_back(f("136013-107.5r",mill_107_start,mill_107_end));v.push_back(f("136013-106.5p",mill_106_start,mill_106_end));
    v.push_back(f("136001-213.7e",mill_sync_start,mill_sync_end));
    if(!set.loadMemory(v,"embedded Millipede ROM",error))return false;
    return set.validateCanonicalMillipede(error);
}
}
