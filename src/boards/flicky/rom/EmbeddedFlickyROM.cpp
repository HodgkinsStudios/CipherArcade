#include "../../../runtime_rom.hpp"
#include <algorithm>
#include <iterator>
#define flicky_epr5978a_116_start (::arcade::runtime::begin("rom/epr5978a.116"))
#define flicky_epr5978a_116_begin (::arcade::runtime::begin("rom/epr5978a.116"))
#define flicky_epr5978a_116_end (::arcade::runtime::end("rom/epr5978a.116"))
#define flicky_epr5979a_109_start (::arcade::runtime::begin("rom/epr5979a.109"))
#define flicky_epr5979a_109_begin (::arcade::runtime::begin("rom/epr5979a.109"))
#define flicky_epr5979a_109_end (::arcade::runtime::end("rom/epr5979a.109"))
#define flicky_epr5869_120_start (::arcade::runtime::begin("rom/epr-5869.120"))
#define flicky_epr5869_120_begin (::arcade::runtime::begin("rom/epr-5869.120"))
#define flicky_epr5869_120_end (::arcade::runtime::end("rom/epr-5869.120"))
#define flicky_epr5868_62_start (::arcade::runtime::begin("rom/epr-5868.62"))
#define flicky_epr5868_62_begin (::arcade::runtime::begin("rom/epr-5868.62"))
#define flicky_epr5868_62_end (::arcade::runtime::end("rom/epr-5868.62"))
#define flicky_epr5867_61_start (::arcade::runtime::begin("rom/epr-5867.61"))
#define flicky_epr5867_61_begin (::arcade::runtime::begin("rom/epr-5867.61"))
#define flicky_epr5867_61_end (::arcade::runtime::end("rom/epr-5867.61"))
#define flicky_epr5866_64_start (::arcade::runtime::begin("rom/epr-5866.64"))
#define flicky_epr5866_64_begin (::arcade::runtime::begin("rom/epr-5866.64"))
#define flicky_epr5866_64_end (::arcade::runtime::end("rom/epr-5866.64"))
#define flicky_epr5865_63_start (::arcade::runtime::begin("rom/epr-5865.63"))
#define flicky_epr5865_63_begin (::arcade::runtime::begin("rom/epr-5865.63"))
#define flicky_epr5865_63_end (::arcade::runtime::end("rom/epr-5865.63"))
#define flicky_epr5864_66_start (::arcade::runtime::begin("rom/epr-5864.66"))
#define flicky_epr5864_66_begin (::arcade::runtime::begin("rom/epr-5864.66"))
#define flicky_epr5864_66_end (::arcade::runtime::end("rom/epr-5864.66"))
#define flicky_epr5863_65_start (::arcade::runtime::begin("rom/epr-5863.65"))
#define flicky_epr5863_65_begin (::arcade::runtime::begin("rom/epr-5863.65"))
#define flicky_epr5863_65_end (::arcade::runtime::end("rom/epr-5863.65"))
#define flicky_epr5855_117_start (::arcade::runtime::begin("rom/epr-5855.117"))
#define flicky_epr5855_117_begin (::arcade::runtime::begin("rom/epr-5855.117"))
#define flicky_epr5855_117_end (::arcade::runtime::end("rom/epr-5855.117"))
#define flicky_epr5856_110_start (::arcade::runtime::begin("rom/epr-5856.110"))
#define flicky_epr5856_110_begin (::arcade::runtime::begin("rom/epr-5856.110"))
#define flicky_epr5856_110_end (::arcade::runtime::end("rom/epr-5856.110"))
#define flicky_pr5317_76_start (::arcade::runtime::begin("rom/pr-5317.76"))
#define flicky_pr5317_76_begin (::arcade::runtime::begin("rom/pr-5317.76"))
#define flicky_pr5317_76_end (::arcade::runtime::end("rom/pr-5317.76"))
#include "EmbeddedFlickyROM.h"
#include "RomSet.h"
#include <vector>













namespace board_flicky {
bool loadEmbeddedFlickyROM(RomSet& set,std::string& error){
    const RomMemoryFile a[]={
      {"epr5978a.116",flicky_epr5978a_116_start,0x4000},{"epr5979a.109",flicky_epr5979a_109_start,0x4000},
      {"epr-5869.120",flicky_epr5869_120_start,0x2000},
      {"epr-5868.62",flicky_epr5868_62_start,0x2000},{"epr-5867.61",flicky_epr5867_61_start,0x2000},
      {"epr-5866.64",flicky_epr5866_64_start,0x2000},{"epr-5865.63",flicky_epr5865_63_start,0x2000},
      {"epr-5864.66",flicky_epr5864_66_start,0x2000},{"epr-5863.65",flicky_epr5863_65_start,0x2000},
      {"epr-5855.117",flicky_epr5855_117_start,0x4000},{"epr-5856.110",flicky_epr5856_110_start,0x4000},
      {"pr-5317.76",flicky_pr5317_76_start,0x0100}};
    std::vector<RomMemoryFile> v(a,a+sizeof(a)/sizeof(a[0]));
    return set.loadMemory(v,"embedded://FlickyArcade",error);
}
}
