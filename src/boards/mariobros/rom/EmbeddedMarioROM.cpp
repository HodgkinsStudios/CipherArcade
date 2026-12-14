#include "../../../runtime_rom.hpp"
#include <algorithm>
#include <iterator>
#define mario_4p_start (::arcade::runtime::begin("rom/tma1-c-4p_1.4p"))
#define mario_4p_begin (::arcade::runtime::begin("rom/tma1-c-4p_1.4p"))
#define mario_4p_end (::arcade::runtime::end("rom/tma1-c-4p_1.4p"))
#define mario_5p_start (::arcade::runtime::begin("rom/tma1-c-5p.5p"))
#define mario_5p_begin (::arcade::runtime::begin("rom/tma1-c-5p.5p"))
#define mario_5p_end (::arcade::runtime::end("rom/tma1-c-5p.5p"))
#define mario_6k_start (::arcade::runtime::begin("rom/tma1-c-6k_e.6k"))
#define mario_6k_begin (::arcade::runtime::begin("rom/tma1-c-6k_e.6k"))
#define mario_6k_end (::arcade::runtime::end("rom/tma1-c-6k_e.6k"))
#define mario_7c_start (::arcade::runtime::begin("rom/tma1-c-7c_f.7c"))
#define mario_7c_begin (::arcade::runtime::begin("rom/tma1-c-7c_f.7c"))
#define mario_7c_end (::arcade::runtime::end("rom/tma1-c-7c_f.7c"))
#define mario_7d_start (::arcade::runtime::begin("rom/tma1-c-7d_f.7d"))
#define mario_7d_begin (::arcade::runtime::begin("rom/tma1-c-7d_f.7d"))
#define mario_7d_end (::arcade::runtime::end("rom/tma1-c-7d_f.7d"))
#define mario_7e_start (::arcade::runtime::begin("rom/tma1-c-7e_f.7e"))
#define mario_7e_begin (::arcade::runtime::begin("rom/tma1-c-7e_f.7e"))
#define mario_7e_end (::arcade::runtime::end("rom/tma1-c-7e_f.7e"))
#define mario_7f_start (::arcade::runtime::begin("rom/tma1-c-7f_f.7f"))
#define mario_7f_begin (::arcade::runtime::begin("rom/tma1-c-7f_f.7f"))
#define mario_7f_end (::arcade::runtime::end("rom/tma1-c-7f_f.7f"))
#define mario_3f_start (::arcade::runtime::begin("rom/tma1-v-3f.3f"))
#define mario_3f_begin (::arcade::runtime::begin("rom/tma1-v-3f.3f"))
#define mario_3f_end (::arcade::runtime::end("rom/tma1-v-3f.3f"))
#define mario_3j_start (::arcade::runtime::begin("rom/tma1-v-3j.3j"))
#define mario_3j_begin (::arcade::runtime::begin("rom/tma1-v-3j.3j"))
#define mario_3j_end (::arcade::runtime::end("rom/tma1-v-3j.3j"))
#define mario_7m_start (::arcade::runtime::begin("rom/tma1-v-7m.7m"))
#define mario_7m_begin (::arcade::runtime::begin("rom/tma1-v-7m.7m"))
#define mario_7m_end (::arcade::runtime::end("rom/tma1-v-7m.7m"))
#define mario_7n_start (::arcade::runtime::begin("rom/tma1-v-7n.7n"))
#define mario_7n_begin (::arcade::runtime::begin("rom/tma1-v-7n.7n"))
#define mario_7n_end (::arcade::runtime::end("rom/tma1-v-7n.7n"))
#define mario_7p_start (::arcade::runtime::begin("rom/tma1-v-7p.7p"))
#define mario_7p_begin (::arcade::runtime::begin("rom/tma1-v-7p.7p"))
#define mario_7p_end (::arcade::runtime::end("rom/tma1-v-7p.7p"))
#define mario_7s_start (::arcade::runtime::begin("rom/tma1-v-7s.7s"))
#define mario_7s_begin (::arcade::runtime::begin("rom/tma1-v-7s.7s"))
#define mario_7s_end (::arcade::runtime::end("rom/tma1-v-7s.7s"))
#define mario_7t_start (::arcade::runtime::begin("rom/tma1-v-7t.7t"))
#define mario_7t_begin (::arcade::runtime::begin("rom/tma1-v-7t.7t"))
#define mario_7t_end (::arcade::runtime::end("rom/tma1-v-7t.7t"))
#define mario_7u_start (::arcade::runtime::begin("rom/tma1-v-7u.7u"))
#define mario_7u_begin (::arcade::runtime::begin("rom/tma1-v-7u.7u"))
#define mario_7u_end (::arcade::runtime::end("rom/tma1-v-7u.7u"))
#include "RomSet.h"
#include <vector>
















namespace board_mariobros {
bool loadEmbeddedMarioROM(RomSet& r,std::string&e){struct F{const char*n;const u8*d;std::size_t s;};const F f[]={
{"tma1-c-4p_1.4p",mario_4p_start,0x200},{"tma1-c-5p.5p",mario_5p_start,0x20},{"tma1-c-6k_e.6k",mario_6k_start,0x1000},{"tma1-c-7c_f.7c",mario_7c_start,0x1000},{"tma1-c-7d_f.7d",mario_7d_start,0x2000},{"tma1-c-7e_f.7e",mario_7e_start,0x2000},{"tma1-c-7f_f.7f",mario_7f_start,0x2000},{"tma1-v-3f.3f",mario_3f_start,0x1000},{"tma1-v-3j.3j",mario_3j_start,0x1000},{"tma1-v-7m.7m",mario_7m_start,0x1000},{"tma1-v-7n.7n",mario_7n_start,0x1000},{"tma1-v-7p.7p",mario_7p_start,0x1000},{"tma1-v-7s.7s",mario_7s_start,0x1000},{"tma1-v-7t.7t",mario_7t_start,0x1000},{"tma1-v-7u.7u",mario_7u_start,0x1000}};std::vector<RomMemoryFile>v;for(std::size_t i=0;i<sizeof(f)/sizeof(f[0]);++i)v.push_back(RomMemoryFile{f[i].n,f[i].d,f[i].s});return r.loadMemory(v,"embedded://MarioBrosArcade/mariof",e);}
}
