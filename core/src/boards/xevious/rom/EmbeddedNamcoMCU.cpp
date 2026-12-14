#include "../../../runtime_rom.hpp"
#include <algorithm>
#include <iterator>
#define chip_0_start (::arcade::runtime::begin("systemfiles/bios/50xx.bin"))
#define chip_0_begin (::arcade::runtime::begin("systemfiles/bios/50xx.bin"))
#define chip_0_end (::arcade::runtime::end("systemfiles/bios/50xx.bin"))
#define chip_1_start (::arcade::runtime::begin("systemfiles/bios/51xx.bin"))
#define chip_1_begin (::arcade::runtime::begin("systemfiles/bios/51xx.bin"))
#define chip_1_end (::arcade::runtime::end("systemfiles/bios/51xx.bin"))
#define chip_2_start (::arcade::runtime::begin("systemfiles/bios/54xx.bin"))
#define chip_2_begin (::arcade::runtime::begin("systemfiles/bios/54xx.bin"))
#define chip_2_end (::arcade::runtime::end("systemfiles/bios/54xx.bin"))




#include "EmbeddedNamcoMCU.h"
#include <cstring>
namespace board_xevious {const std::size_t kEmbeddedNamcoMcuFirmwareCount=3;const McuBlob* findEmbeddedNamcoMcuFirmware(const char* name){const McuBlob fresh[]={{"50xx.bin",chip_0_start,2048,0xa0acbaf7u,"f03c79451e73b3a93c1591cdb27fedc9f130508d"},{"51xx.bin",chip_1_start,1024,0xc2f57ef8u,"50de79e0d6a76bda95ffb02fcce369a79e6abfec"},{"54xx.bin",chip_2_start,1024,0xee7357e0u,"01bdf984a49e8d0cc8761b2cc162fd6434d5afbe"}};static thread_local McuBlob files[sizeof(fresh)/sizeof(fresh[0])];std::copy(std::begin(fresh),std::end(fresh),files);for(auto& f:files)if(std::strcmp(f.name,name)==0)return &f;return nullptr;}
}
