#include "../../../runtime_rom.hpp"
#include <algorithm>
#include <iterator>
#define chip_0_start (::arcade::runtime::begin("rom/aa04.9b"))
#define chip_0_begin (::arcade::runtime::begin("rom/aa04.9b"))
#define chip_0_end (::arcade::runtime::end("rom/aa04.9b"))
#define chip_1_start (::arcade::runtime::begin("rom/aa06.13b"))
#define chip_1_begin (::arcade::runtime::begin("rom/aa06.13b"))
#define chip_1_end (::arcade::runtime::end("rom/aa06.13b"))
#define chip_2_start (::arcade::runtime::begin("rom/aa05.10b"))
#define chip_2_begin (::arcade::runtime::begin("rom/aa05.10b"))
#define chip_2_end (::arcade::runtime::end("rom/aa05.10b"))
#define chip_3_start (::arcade::runtime::begin("rom/aa07.15b"))
#define chip_3_begin (::arcade::runtime::begin("rom/aa07.15b"))
#define chip_3_end (::arcade::runtime::end("rom/aa07.15b"))
#define chip_4_start (::arcade::runtime::begin("rom/ab14.12h"))
#define chip_4_begin (::arcade::runtime::begin("rom/ab14.12h"))
#define chip_4_end (::arcade::runtime::end("rom/ab14.12h"))
#define chip_5_start (::arcade::runtime::begin("rom/aa12.7k"))
#define chip_5_begin (::arcade::runtime::begin("rom/aa12.7k"))
#define chip_5_end (::arcade::runtime::end("rom/aa12.7k"))
#define chip_6_start (::arcade::runtime::begin("rom/ab13.9k"))
#define chip_6_begin (::arcade::runtime::begin("rom/ab13.9k"))
#define chip_6_end (::arcade::runtime::end("rom/ab13.9k"))
#define chip_7_start (::arcade::runtime::begin("rom/ab10.10k"))
#define chip_7_begin (::arcade::runtime::begin("rom/ab10.10k"))
#define chip_7_end (::arcade::runtime::end("rom/ab10.10k"))
#define chip_8_start (::arcade::runtime::begin("rom/ab11.12k"))
#define chip_8_begin (::arcade::runtime::begin("rom/ab11.12k"))
#define chip_8_end (::arcade::runtime::end("rom/ab11.12k"))
#define chip_9_start (::arcade::runtime::begin("rom/aa8.13k"))
#define chip_9_begin (::arcade::runtime::begin("rom/aa8.13k"))
#define chip_9_end (::arcade::runtime::end("rom/aa8.13k"))
#define chip_10_start (::arcade::runtime::begin("rom/ab9.15k"))
#define chip_10_begin (::arcade::runtime::begin("rom/ab9.15k"))
#define chip_10_end (::arcade::runtime::end("rom/ab9.15k"))
#define chip_11_start (::arcade::runtime::begin("rom/ab00.1b"))
#define chip_11_begin (::arcade::runtime::begin("rom/ab00.1b"))
#define chip_11_end (::arcade::runtime::end("rom/ab00.1b"))
#define chip_12_start (::arcade::runtime::begin("rom/ab01.3b"))
#define chip_12_begin (::arcade::runtime::begin("rom/ab01.3b"))
#define chip_12_end (::arcade::runtime::end("rom/ab01.3b"))
#define chip_13_start (::arcade::runtime::begin("rom/ab02.4b"))
#define chip_13_begin (::arcade::runtime::begin("rom/ab02.4b"))
#define chip_13_end (::arcade::runtime::end("rom/ab02.4b"))
#define chip_14_start (::arcade::runtime::begin("rom/ab03.6b"))
#define chip_14_begin (::arcade::runtime::begin("rom/ab03.6b"))
#define chip_14_end (::arcade::runtime::end("rom/ab03.6b"))
















#include "EmbeddedBurgerTimeROM.h"
namespace board_burgertime {
const EmbeddedRomFile* embeddedBurgerTimeRomFiles(std::size_t& count){const EmbeddedRomFile files_fresh[]={{"aa04.9b",chip_0_start,4096},{"aa06.13b",chip_1_start,4096},{"aa05.10b",chip_2_start,4096},{"aa07.15b",chip_3_start,4096},{"ab14.12h",chip_4_start,4096},{"aa12.7k",chip_5_start,4096},{"ab13.9k",chip_6_start,4096},{"ab10.10k",chip_7_start,4096},{"ab11.12k",chip_8_start,4096},{"aa8.13k",chip_9_start,4096},{"ab9.15k",chip_10_start,4096},{"ab00.1b",chip_11_start,2048},{"ab01.3b",chip_12_start,2048},{"ab02.4b",chip_13_start,2048},{"ab03.6b",chip_14_start,2048}};
static thread_local EmbeddedRomFile files[sizeof(files_fresh)/sizeof(files_fresh[0])];
std::copy(std::begin(files_fresh),std::end(files_fresh),files);count=sizeof(files)/sizeof(files[0]);return files;}
}
