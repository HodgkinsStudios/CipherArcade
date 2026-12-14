#include "../../../runtime_rom.hpp"
#include <algorithm>
#include <iterator>
#define chip_0_start (::arcade::runtime::begin("rom/prg1.7f"))
#define chip_0_begin (::arcade::runtime::begin("rom/prg1.7f"))
#define chip_0_end (::arcade::runtime::end("rom/prg1.7f"))
#define chip_1_start (::arcade::runtime::begin("rom/prg2.7j"))
#define chip_1_begin (::arcade::runtime::begin("rom/prg2.7j"))
#define chip_1_end (::arcade::runtime::end("rom/prg2.7j"))
#define chip_2_start (::arcade::runtime::begin("rom/prg3.7l"))
#define chip_2_begin (::arcade::runtime::begin("rom/prg3.7l"))
#define chip_2_end (::arcade::runtime::end("rom/prg3.7l"))
#define chip_3_start (::arcade::runtime::begin("rom/kbe1.ic4"))
#define chip_3_begin (::arcade::runtime::begin("rom/kbe1.ic4"))
#define chip_3_end (::arcade::runtime::end("rom/kbe1.ic4"))
#define chip_4_start (::arcade::runtime::begin("rom/kbe2.ic5"))
#define chip_4_begin (::arcade::runtime::begin("rom/kbe2.ic5"))
#define chip_4_end (::arcade::runtime::end("rom/kbe2.ic5"))
#define chip_5_start (::arcade::runtime::begin("rom/kbe3.ic6"))
#define chip_5_begin (::arcade::runtime::begin("rom/kbe3.ic6"))
#define chip_5_end (::arcade::runtime::end("rom/kbe3.ic6"))
#define chip_6_start (::arcade::runtime::begin("rom/kbe2.ic7"))
#define chip_6_begin (::arcade::runtime::begin("rom/kbe2.ic7"))
#define chip_6_end (::arcade::runtime::end("rom/kbe2.ic7"))
#define chip_7_start (::arcade::runtime::begin("rom/chg1.1h"))
#define chip_7_begin (::arcade::runtime::begin("rom/chg1.1h"))
#define chip_7_end (::arcade::runtime::end("rom/chg1.1h"))
#define chip_8_start (::arcade::runtime::begin("rom/chg2.1k"))
#define chip_8_begin (::arcade::runtime::begin("rom/chg2.1k"))
#define chip_8_end (::arcade::runtime::end("rom/chg2.1k"))
#define chip_9_start (::arcade::runtime::begin("rom/kb2-1"))
#define chip_9_begin (::arcade::runtime::begin("rom/kb2-1"))
#define chip_9_end (::arcade::runtime::end("rom/kb2-1"))











#include "EmbeddedKingBallROM.h"
namespace board_kingballoon {bool loadEmbeddedKingBallROM(KingBallROMSet& out,std::string& error){out.clear();out.add("prg1.7f",chip_0_start,4096);out.add("prg2.7j",chip_1_start,4096);out.add("prg3.7l",chip_2_start,2048);out.add("kbe1.ic4",chip_3_start,2048);out.add("kbe2.ic5",chip_4_start,2048);out.add("kbe3.ic6",chip_5_start,2048);out.add("kbe2.ic7",chip_6_start,2048);out.add("chg1.1h",chip_7_start,2048);out.add("chg2.1k",chip_8_start,2048);out.add("kb2-1",chip_9_start,32);return out.validate(error);}}
