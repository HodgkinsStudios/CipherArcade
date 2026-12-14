#include "../../../runtime_rom.hpp"
#include <algorithm>
#include <iterator>
#define chip_0_start (::arcade::runtime::begin("systemfiles/rom/xvi_1.3p"))
#define chip_0_begin (::arcade::runtime::begin("systemfiles/rom/xvi_1.3p"))
#define chip_0_end (::arcade::runtime::end("systemfiles/rom/xvi_1.3p"))
#define chip_1_start (::arcade::runtime::begin("systemfiles/rom/xvi_2.3m"))
#define chip_1_begin (::arcade::runtime::begin("systemfiles/rom/xvi_2.3m"))
#define chip_1_end (::arcade::runtime::end("systemfiles/rom/xvi_2.3m"))
#define chip_2_start (::arcade::runtime::begin("systemfiles/rom/xvi_3.2m"))
#define chip_2_begin (::arcade::runtime::begin("systemfiles/rom/xvi_3.2m"))
#define chip_2_end (::arcade::runtime::end("systemfiles/rom/xvi_3.2m"))
#define chip_3_start (::arcade::runtime::begin("systemfiles/rom/xvi_4.2l"))
#define chip_3_begin (::arcade::runtime::begin("systemfiles/rom/xvi_4.2l"))
#define chip_3_end (::arcade::runtime::end("systemfiles/rom/xvi_4.2l"))
#define chip_4_start (::arcade::runtime::begin("systemfiles/rom/xvi_5.3f"))
#define chip_4_begin (::arcade::runtime::begin("systemfiles/rom/xvi_5.3f"))
#define chip_4_end (::arcade::runtime::end("systemfiles/rom/xvi_5.3f"))
#define chip_5_start (::arcade::runtime::begin("systemfiles/rom/xvi_6.3j"))
#define chip_5_begin (::arcade::runtime::begin("systemfiles/rom/xvi_6.3j"))
#define chip_5_end (::arcade::runtime::end("systemfiles/rom/xvi_6.3j"))
#define chip_6_start (::arcade::runtime::begin("systemfiles/rom/xvi_7.2c"))
#define chip_6_begin (::arcade::runtime::begin("systemfiles/rom/xvi_7.2c"))
#define chip_6_end (::arcade::runtime::end("systemfiles/rom/xvi_7.2c"))
#define chip_7_start (::arcade::runtime::begin("systemfiles/rom/xvi_12.3b"))
#define chip_7_begin (::arcade::runtime::begin("systemfiles/rom/xvi_12.3b"))
#define chip_7_end (::arcade::runtime::end("systemfiles/rom/xvi_12.3b"))
#define chip_8_start (::arcade::runtime::begin("systemfiles/rom/xvi_13.3c"))
#define chip_8_begin (::arcade::runtime::begin("systemfiles/rom/xvi_13.3c"))
#define chip_8_end (::arcade::runtime::end("systemfiles/rom/xvi_13.3c"))
#define chip_9_start (::arcade::runtime::begin("systemfiles/rom/xvi_14.3d"))
#define chip_9_begin (::arcade::runtime::begin("systemfiles/rom/xvi_14.3d"))
#define chip_9_end (::arcade::runtime::end("systemfiles/rom/xvi_14.3d"))
#define chip_10_start (::arcade::runtime::begin("systemfiles/rom/xvi_15.4m"))
#define chip_10_begin (::arcade::runtime::begin("systemfiles/rom/xvi_15.4m"))
#define chip_10_end (::arcade::runtime::end("systemfiles/rom/xvi_15.4m"))
#define chip_11_start (::arcade::runtime::begin("systemfiles/rom/xvi_17.4p"))
#define chip_11_begin (::arcade::runtime::begin("systemfiles/rom/xvi_17.4p"))
#define chip_11_end (::arcade::runtime::end("systemfiles/rom/xvi_17.4p"))
#define chip_12_start (::arcade::runtime::begin("systemfiles/rom/xvi_16.4n"))
#define chip_12_begin (::arcade::runtime::begin("systemfiles/rom/xvi_16.4n"))
#define chip_12_end (::arcade::runtime::end("systemfiles/rom/xvi_16.4n"))
#define chip_13_start (::arcade::runtime::begin("systemfiles/rom/xvi_18.4r"))
#define chip_13_begin (::arcade::runtime::begin("systemfiles/rom/xvi_18.4r"))
#define chip_13_end (::arcade::runtime::end("systemfiles/rom/xvi_18.4r"))
#define chip_14_start (::arcade::runtime::begin("systemfiles/rom/xvi_9.2a"))
#define chip_14_begin (::arcade::runtime::begin("systemfiles/rom/xvi_9.2a"))
#define chip_14_end (::arcade::runtime::end("systemfiles/rom/xvi_9.2a"))
#define chip_15_start (::arcade::runtime::begin("systemfiles/rom/xvi_10.2b"))
#define chip_15_begin (::arcade::runtime::begin("systemfiles/rom/xvi_10.2b"))
#define chip_15_end (::arcade::runtime::end("systemfiles/rom/xvi_10.2b"))
#define chip_16_start (::arcade::runtime::begin("systemfiles/rom/xvi_11.2c"))
#define chip_16_begin (::arcade::runtime::begin("systemfiles/rom/xvi_11.2c"))
#define chip_16_end (::arcade::runtime::end("systemfiles/rom/xvi_11.2c"))
#define chip_17_start (::arcade::runtime::begin("systemfiles/rom/xvi-8.6a"))
#define chip_17_begin (::arcade::runtime::begin("systemfiles/rom/xvi-8.6a"))
#define chip_17_end (::arcade::runtime::end("systemfiles/rom/xvi-8.6a"))
#define chip_18_start (::arcade::runtime::begin("systemfiles/rom/xvi-9.6d"))
#define chip_18_begin (::arcade::runtime::begin("systemfiles/rom/xvi-9.6d"))
#define chip_18_end (::arcade::runtime::end("systemfiles/rom/xvi-9.6d"))
#define chip_19_start (::arcade::runtime::begin("systemfiles/rom/xvi-10.6e"))
#define chip_19_begin (::arcade::runtime::begin("systemfiles/rom/xvi-10.6e"))
#define chip_19_end (::arcade::runtime::end("systemfiles/rom/xvi-10.6e"))
#define chip_20_start (::arcade::runtime::begin("systemfiles/rom/xvi-7.4h"))
#define chip_20_begin (::arcade::runtime::begin("systemfiles/rom/xvi-7.4h"))
#define chip_20_end (::arcade::runtime::end("systemfiles/rom/xvi-7.4h"))
#define chip_21_start (::arcade::runtime::begin("systemfiles/rom/xvi-6.4f"))
#define chip_21_begin (::arcade::runtime::begin("systemfiles/rom/xvi-6.4f"))
#define chip_21_end (::arcade::runtime::end("systemfiles/rom/xvi-6.4f"))
#define chip_22_start (::arcade::runtime::begin("systemfiles/rom/xvi-4.3l"))
#define chip_22_begin (::arcade::runtime::begin("systemfiles/rom/xvi-4.3l"))
#define chip_22_end (::arcade::runtime::end("systemfiles/rom/xvi-4.3l"))
#define chip_23_start (::arcade::runtime::begin("systemfiles/rom/xvi-5.3m"))
#define chip_23_begin (::arcade::runtime::begin("systemfiles/rom/xvi-5.3m"))
#define chip_23_end (::arcade::runtime::end("systemfiles/rom/xvi-5.3m"))
#define chip_24_start (::arcade::runtime::begin("systemfiles/rom/xvi-2.7n"))
#define chip_24_begin (::arcade::runtime::begin("systemfiles/rom/xvi-2.7n"))
#define chip_24_end (::arcade::runtime::end("systemfiles/rom/xvi-2.7n"))
#define chip_25_start (::arcade::runtime::begin("systemfiles/rom/xvi-1.5n"))
#define chip_25_begin (::arcade::runtime::begin("systemfiles/rom/xvi-1.5n"))
#define chip_25_end (::arcade::runtime::end("systemfiles/rom/xvi-1.5n"))



























#include "EmbeddedXeviousROM.h"
#include <cstring>
namespace board_xevious {const std::size_t kEmbeddedXeviousRomCount=26;const RomBlob* findEmbeddedXeviousRom(const char* name){const RomBlob fresh[]={{"xvi_1.3p",chip_0_start,4096,0x09964ddau},{"xvi_2.3m",chip_1_start,4096,0x60ecce84u},{"xvi_3.2m",chip_2_start,4096,0x79754b7du},{"xvi_4.2l",chip_3_start,4096,0xc7d4bbf0u},{"xvi_5.3f",chip_4_start,4096,0xc85b703fu},{"xvi_6.3j",chip_5_start,4096,0xe18cdaadu},{"xvi_7.2c",chip_6_start,4096,0xdd35cf1cu},{"xvi_12.3b",chip_7_start,4096,0x088c8b26u},{"xvi_13.3c",chip_8_start,4096,0xde60ba25u},{"xvi_14.3d",chip_9_start,4096,0x535cdbbcu},{"xvi_15.4m",chip_10_start,8192,0xdc2c0ecbu},{"xvi_17.4p",chip_11_start,8192,0xdfb587ceu},{"xvi_16.4n",chip_12_start,4096,0x605ca889u},{"xvi_18.4r",chip_13_start,8192,0x02417d19u},{"xvi_9.2a",chip_14_start,4096,0x57ed9879u},{"xvi_10.2b",chip_15_start,8192,0xae3ba9e5u},{"xvi_11.2c",chip_16_start,4096,0x31e244ddu},{"xvi-8.6a",chip_17_start,256,0x5cc2727fu},{"xvi-9.6d",chip_18_start,256,0x5c8796ccu},{"xvi-10.6e",chip_19_start,256,0x3cb60975u},{"xvi-7.4h",chip_20_start,512,0x22d98032u},{"xvi-6.4f",chip_21_start,512,0x3a7599f0u},{"xvi-4.3l",chip_22_start,512,0xfd8b9d91u},{"xvi-5.3m",chip_23_start,512,0xbf906d82u},{"xvi-2.7n",chip_24_start,256,0x550f06bcu},{"xvi-1.5n",chip_25_start,256,0x77245b66u}};static thread_local RomBlob files[sizeof(fresh)/sizeof(fresh[0])];std::copy(std::begin(fresh),std::end(fresh),files);for(auto& f:files)if(std::strcmp(f.name,name)==0)return &f;return nullptr;}
}
