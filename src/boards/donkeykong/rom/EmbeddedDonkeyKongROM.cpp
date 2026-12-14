#include "../../../runtime_rom.hpp"
#include <algorithm>
#include <iterator>
#define rom_14_start (::arcade::runtime::begin("rom/v-5e.bpr"))
#define rom_14_begin (::arcade::runtime::begin("rom/v-5e.bpr"))
#define rom_14_end (::arcade::runtime::end("rom/v-5e.bpr"))
#define rom_13_start (::arcade::runtime::begin("rom/c-2j.bpr"))
#define rom_13_begin (::arcade::runtime::begin("rom/c-2j.bpr"))
#define rom_13_end (::arcade::runtime::end("rom/c-2j.bpr"))
#define rom_12_start (::arcade::runtime::begin("rom/c-2k.bpr"))
#define rom_12_begin (::arcade::runtime::begin("rom/c-2k.bpr"))
#define rom_12_end (::arcade::runtime::end("rom/c-2k.bpr"))
#define rom_11_start (::arcade::runtime::begin("rom/l_4s_b.bin"))
#define rom_11_begin (::arcade::runtime::begin("rom/l_4s_b.bin"))
#define rom_11_end (::arcade::runtime::end("rom/l_4s_b.bin"))
#define rom_10_start (::arcade::runtime::begin("rom/l_4r_b.bin"))
#define rom_10_begin (::arcade::runtime::begin("rom/l_4r_b.bin"))
#define rom_10_end (::arcade::runtime::end("rom/l_4r_b.bin"))
#define rom_09_start (::arcade::runtime::begin("rom/l_4n_b.bin"))
#define rom_09_begin (::arcade::runtime::begin("rom/l_4n_b.bin"))
#define rom_09_end (::arcade::runtime::end("rom/l_4n_b.bin"))
#define rom_08_start (::arcade::runtime::begin("rom/l_4m_b.bin"))
#define rom_08_begin (::arcade::runtime::begin("rom/l_4m_b.bin"))
#define rom_08_end (::arcade::runtime::end("rom/l_4m_b.bin"))
#define rom_07_start (::arcade::runtime::begin("rom/v_5k_b.bin"))
#define rom_07_begin (::arcade::runtime::begin("rom/v_5k_b.bin"))
#define rom_07_end (::arcade::runtime::end("rom/v_5k_b.bin"))
#define rom_06_start (::arcade::runtime::begin("rom/v_5h_b.bin"))
#define rom_06_begin (::arcade::runtime::begin("rom/v_5h_b.bin"))
#define rom_06_end (::arcade::runtime::end("rom/v_5h_b.bin"))
#define rom_05_start (::arcade::runtime::begin("rom/s_3j_b.bin"))
#define rom_05_begin (::arcade::runtime::begin("rom/s_3j_b.bin"))
#define rom_05_end (::arcade::runtime::end("rom/s_3j_b.bin"))
#define rom_04_start (::arcade::runtime::begin("rom/s_3i_b.bin"))
#define rom_04_begin (::arcade::runtime::begin("rom/s_3i_b.bin"))
#define rom_04_end (::arcade::runtime::end("rom/s_3i_b.bin"))
#define rom_03_start (::arcade::runtime::begin("rom/c_5k_b.bin"))
#define rom_03_begin (::arcade::runtime::begin("rom/c_5k_b.bin"))
#define rom_03_end (::arcade::runtime::end("rom/c_5k_b.bin"))
#define rom_02_start (::arcade::runtime::begin("rom/5h.cpu"))
#define rom_02_begin (::arcade::runtime::begin("rom/5h.cpu"))
#define rom_02_end (::arcade::runtime::end("rom/5h.cpu"))
#define rom_01_start (::arcade::runtime::begin("rom/5g.cpu"))
#define rom_01_begin (::arcade::runtime::begin("rom/5g.cpu"))
#define rom_01_end (::arcade::runtime::end("rom/5g.cpu"))
#define rom_00_start (::arcade::runtime::begin("rom/c_5f_b.bin"))
#define rom_00_begin (::arcade::runtime::begin("rom/c_5f_b.bin"))
#define rom_00_end (::arcade::runtime::end("rom/c_5f_b.bin"))
















#include "EmbeddedDonkeyKongROM.h"
#include <algorithm>
namespace board_donkeykong { namespace {
















static u32 crc32(const unsigned char* data, std::size_t size) {
    u32 crc=0xffffffffu;
    for (std::size_t i=0;i<size;++i) {
        crc^=static_cast<u32>(data[i]);
        for (int bit=0;bit<8;++bit)
            crc=(crc>>1)^(0xedb88320u & static_cast<u32>(0u-(crc&1u)));
    }
    return crc^0xffffffffu;
}

static bool validateChip(const unsigned char* data,std::size_t size,std::size_t expectedSize,
                         u32 expectedCrc,const char* name,std::string& error) {
    if (size!=expectedSize) { error=std::string("Embedded ROM size mismatch: ")+name; return false; }
    if (crc32(data,size)!=expectedCrc) { error=std::string("Embedded ROM CRC32 mismatch: ")+name; return false; }
    return true;
}

} // namespace
bool loadEmbeddedDonkeyKongRomSet(EmbeddedDonkeyKongRomSet& out, std::string& error) {
    error.clear();
    if (!validateChip(rom_00_start,4096,4096,0x424f2b11u,"c_5f_b.bin",error) ||
        !validateChip(rom_01_start,4096,4096,0xd326599bu,"5g.cpu",error) ||
        !validateChip(rom_02_start,4096,4096,0xff31ac89u,"5h.cpu",error) ||
        !validateChip(rom_03_start,4096,4096,0x394d6007u,"c_5k_b.bin",error) ||
        !validateChip(rom_04_start,2048,2048,0x45a4ed06u,"s_3i_b.bin",error) ||
        !validateChip(rom_05_start,2048,2048,0x4743fe92u,"s_3j_b.bin",error) ||
        !validateChip(rom_06_start,2048,2048,0x12c8c95du,"v_5h_b.bin",error) ||
        !validateChip(rom_07_start,2048,2048,0x3684f914u,"v_5k_b.bin",error) ||
        !validateChip(rom_08_start,2048,2048,0x59f8054du,"l_4m_b.bin",error) ||
        !validateChip(rom_09_start,2048,2048,0x672e4714u,"l_4n_b.bin",error) ||
        !validateChip(rom_10_start,2048,2048,0xfeaa59eeu,"l_4r_b.bin",error) ||
        !validateChip(rom_11_start,2048,2048,0x20f2ef7eu,"l_4s_b.bin",error) ||
        !validateChip(rom_12_start,256,256,0xe273ede5u,"c-2k.bpr",error) ||
        !validateChip(rom_13_start,256,256,0xd6412358u,"c-2j.bpr",error) ||
        !validateChip(rom_14_start,256,256,0xb869b8f5u,"v-5e.bpr",error)) return false;
    out.main.fill(0xff); out.sound.fill(0xff); out.chars.fill(0); out.sprites.fill(0); out.proms.fill(0);
    std::copy(rom_00_start, rom_00_start+4096, out.main.begin()+0x0000);
    std::copy(rom_01_start, rom_01_start+4096, out.main.begin()+0x1000);
    std::copy(rom_02_start, rom_02_start+4096, out.main.begin()+0x2000);
    std::copy(rom_03_start, rom_03_start+4096, out.main.begin()+0x3000);
    std::copy(rom_04_start, rom_04_start+2048, out.sound.begin()+0x0000);
    std::copy(rom_04_start, rom_04_start+2048, out.sound.begin()+0x0800);
    std::copy(rom_05_start, rom_05_start+2048, out.sound.begin()+0x1000);
    std::copy(rom_06_start, rom_06_start+2048, out.chars.begin()+0x0000);
    std::copy(rom_07_start, rom_07_start+2048, out.chars.begin()+0x0800);
    std::copy(rom_08_start, rom_08_start+2048, out.sprites.begin()+0x0000);
    std::copy(rom_09_start, rom_09_start+2048, out.sprites.begin()+0x0800);
    std::copy(rom_10_start, rom_10_start+2048, out.sprites.begin()+0x1000);
    std::copy(rom_11_start, rom_11_start+2048, out.sprites.begin()+0x1800);
    std::copy(rom_12_start, rom_12_start+256, out.proms.begin()+0x0000);
    std::copy(rom_13_start, rom_13_start+256, out.proms.begin()+0x0100);
    std::copy(rom_14_start, rom_14_start+256, out.proms.begin()+0x0200);
    return true;
}
} // namespace board_donkeykong
