#include "../../../runtime_rom.hpp"
#include <algorithm>
#include <iterator>
#define frogger_rom_26_start (::arcade::runtime::begin("rom/frogger.26"))
#define frogger_rom_26_begin (::arcade::runtime::begin("rom/frogger.26"))
#define frogger_rom_26_end (::arcade::runtime::end("rom/frogger.26"))
#define frogger_rom_27_start (::arcade::runtime::begin("rom/frogger.27"))
#define frogger_rom_27_begin (::arcade::runtime::begin("rom/frogger.27"))
#define frogger_rom_27_end (::arcade::runtime::end("rom/frogger.27"))
#define frogger_rom_7_start (::arcade::runtime::begin("rom/frsm3.7"))
#define frogger_rom_7_begin (::arcade::runtime::begin("rom/frsm3.7"))
#define frogger_rom_7_end (::arcade::runtime::end("rom/frsm3.7"))
#define frogger_rom_608_start (::arcade::runtime::begin("rom/frogger.608"))
#define frogger_rom_608_begin (::arcade::runtime::begin("rom/frogger.608"))
#define frogger_rom_608_end (::arcade::runtime::end("rom/frogger.608"))
#define frogger_rom_609_start (::arcade::runtime::begin("rom/frogger.609"))
#define frogger_rom_609_begin (::arcade::runtime::begin("rom/frogger.609"))
#define frogger_rom_609_end (::arcade::runtime::end("rom/frogger.609"))
#define frogger_rom_610_start (::arcade::runtime::begin("rom/frogger.610"))
#define frogger_rom_610_begin (::arcade::runtime::begin("rom/frogger.610"))
#define frogger_rom_610_end (::arcade::runtime::end("rom/frogger.610"))
#define frogger_rom_607_start (::arcade::runtime::begin("rom/frogger.607"))
#define frogger_rom_607_begin (::arcade::runtime::begin("rom/frogger.607"))
#define frogger_rom_607_end (::arcade::runtime::end("rom/frogger.607"))
#define frogger_rom_606_start (::arcade::runtime::begin("rom/frogger.606"))
#define frogger_rom_606_begin (::arcade::runtime::begin("rom/frogger.606"))
#define frogger_rom_606_end (::arcade::runtime::end("rom/frogger.606"))
#define frogger_prom_start (::arcade::runtime::begin("rom/pr-91.6l"))
#define frogger_prom_begin (::arcade::runtime::begin("rom/pr-91.6l"))
#define frogger_prom_end (::arcade::runtime::end("rom/pr-91.6l"))










#include "EmbeddedFroggerROM.h"
#include <algorithm>
#include <cstring>

#if !defined(__GNUC__)
#endif

// ROM bytes are assembled straight into .rodata.  The executable therefore
// has no runtime dependency on a ROM directory or external arcade ROM files.


extern "C" {









}

namespace board_frogger {
namespace {
size_t span(const unsigned char* begin, const unsigned char* end) {
    return static_cast<size_t>(end - begin);
}
void swapD0D1(u8& v) {
    v = static_cast<u8>((v & 0xfc) | ((v & 1) << 1) | ((v & 2) >> 1));
}
}

bool loadEmbeddedFroggerROM(EmbeddedFroggerROM& out, std::string& error) {
    struct Check { const char* name; const unsigned char* b; const unsigned char* e; size_t n; };
    const Check checks[] = {
        {"frogger.26", frogger_rom_26_begin, frogger_rom_26_end, 0x1000},
        {"frogger.27", frogger_rom_27_begin, frogger_rom_27_end, 0x1000},
        {"frsm3.7", frogger_rom_7_begin, frogger_rom_7_end, 0x1000},
        {"frogger.608", frogger_rom_608_begin, frogger_rom_608_end, 0x0800},
        {"frogger.609", frogger_rom_609_begin, frogger_rom_609_end, 0x0800},
        {"frogger.610", frogger_rom_610_begin, frogger_rom_610_end, 0x0800},
        {"frogger.607", frogger_rom_607_begin, frogger_rom_607_end, 0x0800},
        {"frogger.606", frogger_rom_606_begin, frogger_rom_606_end, 0x0800},
        {"pr-91.6l", frogger_prom_begin, frogger_prom_end, 0x20}
    };
    for (size_t i = 0; i < sizeof(checks)/sizeof(checks[0]); ++i) {
        if (span(checks[i].b, checks[i].e) != checks[i].n) {
            error = std::string("embedded ROM has unexpected size: ") + checks[i].name;
            return false;
        }
    }

    out.main_program.fill(0xff);
    std::memcpy(&out.main_program[0x0000], frogger_rom_26_begin, 0x1000);
    std::memcpy(&out.main_program[0x1000], frogger_rom_27_begin, 0x1000);
    std::memcpy(&out.main_program[0x2000], frogger_rom_7_begin, 0x1000);

    out.sound_program.fill(0xff);
    std::memcpy(&out.sound_program[0x0000], frogger_rom_608_begin, 0x0800);
    std::memcpy(&out.sound_program[0x0800], frogger_rom_609_begin, 0x0800);
    std::memcpy(&out.sound_program[0x1000], frogger_rom_610_begin, 0x0800);
    // Frogger's first sound ROM is wired with D0/D1 exchanged.
    for (size_t i = 0; i < 0x0800; ++i)
        swapD0D1(out.sound_program[i]);

    out.graphics.clear();
    out.graphics.reserve(0x1000);
    out.graphics.insert(out.graphics.end(), frogger_rom_607_begin, frogger_rom_607_end);
    out.graphics.insert(out.graphics.end(), frogger_rom_606_begin, frogger_rom_606_end);

    out.color_prom.assign(frogger_prom_begin, frogger_prom_end);
    error.clear();
    return true;
}

} // namespace board_frogger
