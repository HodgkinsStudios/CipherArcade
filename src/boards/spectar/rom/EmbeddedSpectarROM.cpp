#include "../../../runtime_rom.hpp"
#include <algorithm>
#include <iterator>
#define spectar_spl11a3_start (::arcade::runtime::begin("rom/spl11a-3"))
#define spectar_spl11a3_begin (::arcade::runtime::begin("rom/spl11a-3"))
#define spectar_spl11a3_end (::arcade::runtime::end("rom/spl11a-3"))
#define spectar_spl10a2_start (::arcade::runtime::begin("rom/spl10a-2"))
#define spectar_spl10a2_begin (::arcade::runtime::begin("rom/spl10a-2"))
#define spectar_spl10a2_end (::arcade::runtime::end("rom/spl10a-2"))
#define spectar_spl9a3_start (::arcade::runtime::begin("rom/spl9a-3"))
#define spectar_spl9a3_begin (::arcade::runtime::begin("rom/spl9a-3"))
#define spectar_spl9a3_end (::arcade::runtime::end("rom/spl9a-3"))
#define spectar_spl8a2_start (::arcade::runtime::begin("rom/spl8a-2"))
#define spectar_spl8a2_begin (::arcade::runtime::begin("rom/spl8a-2"))
#define spectar_spl8a2_end (::arcade::runtime::end("rom/spl8a-2"))
#define spectar_spl7a2_start (::arcade::runtime::begin("rom/spl7a-2"))
#define spectar_spl7a2_begin (::arcade::runtime::begin("rom/spl7a-2"))
#define spectar_spl7a2_end (::arcade::runtime::end("rom/spl7a-2"))
#define spectar_spl6a2_start (::arcade::runtime::begin("rom/spl6a-2"))
#define spectar_spl6a2_begin (::arcade::runtime::begin("rom/spl6a-2"))
#define spectar_spl6a2_end (::arcade::runtime::end("rom/spl6a-2"))
#define spectar_hrl11d2_start (::arcade::runtime::begin("rom/hrl11d-2"))
#define spectar_hrl11d2_begin (::arcade::runtime::begin("rom/hrl11d-2"))
#define spectar_hrl11d2_end (::arcade::runtime::end("rom/hrl11d-2"))
#include "EmbeddedSpectarROM.h"
#include "../core/SpectarBus.h"
#include <cstddef>
#include <cstring>











namespace board_spectar {

bool loadEmbeddedSpectarROM(SpectarBus& bus, std::string& error) {
    error.clear();
    struct Program { u16 address; const u8* data; };
    const Program p[] = {
        {0x1000, spectar_spl11a3_start}, {0x1800, spectar_spl10a2_start},
        {0x2000, spectar_spl9a3_start},  {0x2800, spectar_spl8a2_start},
        {0x3000, spectar_spl7a2_start},  {0x3800, spectar_spl6a2_start}
    };
    for (std::size_t i=0;i<sizeof(p)/sizeof(p[0]);++i) {
        if (!bus.installProgramRom(p[i].address,p[i].data,0x800)) {
            error="Could not install embedded Spectar program ROM."; return false;
        }
    }
    // hrl11d-2 is a 0x800-byte dump whose first 0x400 bytes are all FF.
    // MAME ROM_CONTINUE overwrites that half with the second 0x400 bytes.
    if (!bus.installSpriteRom(spectar_hrl11d2_start + 0x400, 0x400)) {
        error="Could not install embedded Spectar sprite ROM."; return false;
    }
    return true;
}

} // namespace board_spectar
