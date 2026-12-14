#include "../../../runtime_rom.hpp"
#include <algorithm>
#include <iterator>
#define doki_7356_start (::arcade::runtime::begin("rom/epr-7356.ic1"))
#define doki_7356_begin (::arcade::runtime::begin("rom/epr-7356.ic1"))
#define doki_7356_end (::arcade::runtime::end("rom/epr-7356.ic1"))
#define doki_7357_start (::arcade::runtime::begin("rom/epr-7357.ic2"))
#define doki_7357_begin (::arcade::runtime::begin("rom/epr-7357.ic2"))
#define doki_7357_end (::arcade::runtime::end("rom/epr-7357.ic2"))
#define doki_7358_start (::arcade::runtime::begin("rom/epr-7358.ic3"))
#define doki_7358_begin (::arcade::runtime::begin("rom/epr-7358.ic3"))
#define doki_7358_end (::arcade::runtime::end("rom/epr-7358.ic3"))
#include "EmbeddedDokiROM.h"
#include <algorithm>







namespace board_dokidokipenguinland {

bool loadEmbeddedDokiROM(std::array<u8, 0xC000>& out, std::string& error) {
    std::copy(doki_7356_start, doki_7356_start + 0x4000, out.begin() + 0x0000);
    std::copy(doki_7357_start, doki_7357_start + 0x4000, out.begin() + 0x4000);
    std::copy(doki_7358_start, doki_7358_start + 0x4000, out.begin() + 0x8000);
    error.clear();
    return true;
}

} // namespace board_dokidokipenguinland
