#include "../../../runtime_rom.hpp"
#include <algorithm>
#include <iterator>
#define atetris_program_start (::arcade::runtime::begin("rom/136066-1100.45f"))
#define atetris_program_begin (::arcade::runtime::begin("rom/136066-1100.45f"))
#define atetris_program_end (::arcade::runtime::end("rom/136066-1100.45f"))
#define atetris_tiles_start (::arcade::runtime::begin("rom/136066-1101.35a"))
#define atetris_tiles_begin (::arcade::runtime::begin("rom/136066-1101.35a"))
#define atetris_tiles_end (::arcade::runtime::end("rom/136066-1101.35a"))



#include "EmbeddedTetrisROM.h"
#include <cstddef>

namespace board_tetris {

extern "C" {




}

#if defined(__GNUC__)

#endif

bool loadEmbeddedTetrisROM(std::vector<u8>& program, std::vector<u8>& tiles, std::string& error) {
#if !defined(__GNUC__)
    error = "Embedded ROM build requires GCC-compatible ROM loading support.";
    return false;
#else
    const std::ptrdiff_t psize = atetris_program_end - atetris_program_begin;
    const std::ptrdiff_t tsize = atetris_tiles_end - atetris_tiles_begin;
    if (psize != 0x10000 || tsize != 0x10000) {
        error = "Embedded Tetris ROM size mismatch (expected two 65536-byte images).";
        return false;
    }
    program.assign(atetris_program_begin, atetris_program_end);
    tiles.assign(atetris_tiles_begin, atetris_tiles_end);
    error.clear();
    return true;
#endif
}

} // namespace board_tetris
