#include "../../../runtime_rom.hpp"
#include <algorithm>
#include <iterator>
#define qb_bg0_start (::arcade::runtime::begin("systemfiles/rom/qb-bg0.bin"))
#define qb_bg0_begin (::arcade::runtime::begin("systemfiles/rom/qb-bg0.bin"))
#define qb_bg0_end (::arcade::runtime::end("systemfiles/rom/qb-bg0.bin"))
#define qb_bg1_start (::arcade::runtime::begin("systemfiles/rom/qb-bg1.bin"))
#define qb_bg1_begin (::arcade::runtime::begin("systemfiles/rom/qb-bg1.bin"))
#define qb_bg1_end (::arcade::runtime::end("systemfiles/rom/qb-bg1.bin"))
#define qb_rom2_start (::arcade::runtime::begin("systemfiles/rom/qb-rom2.bin"))
#define qb_rom2_begin (::arcade::runtime::begin("systemfiles/rom/qb-rom2.bin"))
#define qb_rom2_end (::arcade::runtime::end("systemfiles/rom/qb-rom2.bin"))
#define qb_rom1_start (::arcade::runtime::begin("systemfiles/rom/qb-rom1.bin"))
#define qb_rom1_begin (::arcade::runtime::begin("systemfiles/rom/qb-rom1.bin"))
#define qb_rom1_end (::arcade::runtime::end("systemfiles/rom/qb-rom1.bin"))
#define qb_rom0_start (::arcade::runtime::begin("systemfiles/rom/qb-rom0.bin"))
#define qb_rom0_begin (::arcade::runtime::begin("systemfiles/rom/qb-rom0.bin"))
#define qb_rom0_end (::arcade::runtime::end("systemfiles/rom/qb-rom0.bin"))
#define qb_fg1_start (::arcade::runtime::begin("systemfiles/rom/qb-fg1.bin"))
#define qb_fg1_begin (::arcade::runtime::begin("systemfiles/rom/qb-fg1.bin"))
#define qb_fg1_end (::arcade::runtime::end("systemfiles/rom/qb-fg1.bin"))
#define qb_fg0_start (::arcade::runtime::begin("systemfiles/rom/qb-fg0.bin"))
#define qb_fg0_begin (::arcade::runtime::begin("systemfiles/rom/qb-fg0.bin"))
#define qb_fg0_end (::arcade::runtime::end("systemfiles/rom/qb-fg0.bin"))
#define qb_fg2_start (::arcade::runtime::begin("systemfiles/rom/qb-fg2.bin"))
#define qb_fg2_begin (::arcade::runtime::begin("systemfiles/rom/qb-fg2.bin"))
#define qb_fg2_end (::arcade::runtime::end("systemfiles/rom/qb-fg2.bin"))
#define qb_fg3_start (::arcade::runtime::begin("systemfiles/rom/qb-fg3.bin"))
#define qb_fg3_begin (::arcade::runtime::begin("systemfiles/rom/qb-fg3.bin"))
#define qb_fg3_end (::arcade::runtime::end("systemfiles/rom/qb-fg3.bin"))
#define qb_snd1_start (::arcade::runtime::begin("systemfiles/rom/qb-snd1.bin"))
#define qb_snd1_begin (::arcade::runtime::begin("systemfiles/rom/qb-snd1.bin"))
#define qb_snd1_end (::arcade::runtime::end("systemfiles/rom/qb-snd1.bin"))
#define qb_snd2_start (::arcade::runtime::begin("systemfiles/rom/qb-snd2.bin"))
#define qb_snd2_begin (::arcade::runtime::begin("systemfiles/rom/qb-snd2.bin"))
#define qb_snd2_end (::arcade::runtime::end("systemfiles/rom/qb-snd2.bin"))












// Created by Jacob Hodgkins

#include "EmbeddedQBertROM.h"

#include <algorithm>

namespace board_qbert {


bool loadEmbeddedQBertROM(EmbeddedQBertROM& out, std::string& error) {
    


    out.main.fill(0xff);
    std::copy(qb_rom2_start, qb_rom2_start + 0x2000, out.main.begin() + 0xa000);
    std::copy(qb_rom1_start, qb_rom1_start + 0x2000, out.main.begin() + 0xc000);
    std::copy(qb_rom0_start, qb_rom0_start + 0x2000, out.main.begin() + 0xe000);
    std::copy(qb_snd1_start, qb_snd1_start + 0x800, out.sound.begin());
    std::copy(qb_snd2_start, qb_snd2_start + 0x800, out.sound.begin() + 0x800);
    std::copy(qb_bg0_start, qb_bg0_start + 0x1000, out.bg.begin());
    std::copy(qb_bg1_start, qb_bg1_start + 0x1000, out.bg.begin() + 0x1000);
    std::copy(qb_fg3_start, qb_fg3_start + 0x2000, out.sprites.begin());
    std::copy(qb_fg2_start, qb_fg2_start + 0x2000, out.sprites.begin() + 0x2000);
    std::copy(qb_fg1_start, qb_fg1_start + 0x2000, out.sprites.begin() + 0x4000);
    std::copy(qb_fg0_start, qb_fg0_start + 0x2000, out.sprites.begin() + 0x6000);
    error.clear();
    return true;
}

} // namespace board_qbert
