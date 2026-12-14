#include "../../../runtime_rom.hpp"
#include <algorithm>
#include <iterator>
#define cen_307_start (::arcade::runtime::begin("rom/136001-307.d1"))
#define cen_307_begin (::arcade::runtime::begin("rom/136001-307.d1"))
#define cen_307_end (::arcade::runtime::end("rom/136001-307.d1"))
#define cen_308_start (::arcade::runtime::begin("rom/136001-308.e1"))
#define cen_308_begin (::arcade::runtime::begin("rom/136001-308.e1"))
#define cen_308_end (::arcade::runtime::end("rom/136001-308.e1"))
#define cen_309_start (::arcade::runtime::begin("rom/136001-309.fh1"))
#define cen_309_begin (::arcade::runtime::begin("rom/136001-309.fh1"))
#define cen_309_end (::arcade::runtime::end("rom/136001-309.fh1"))
#define cen_310_start (::arcade::runtime::begin("rom/136001-310.j1"))
#define cen_310_begin (::arcade::runtime::begin("rom/136001-310.j1"))
#define cen_310_end (::arcade::runtime::end("rom/136001-310.j1"))
#define cen_211_start (::arcade::runtime::begin("rom/136001-211.f7"))
#define cen_211_begin (::arcade::runtime::begin("rom/136001-211.f7"))
#define cen_211_end (::arcade::runtime::end("rom/136001-211.f7"))
#define cen_212_start (::arcade::runtime::begin("rom/136001-212.hj7"))
#define cen_212_begin (::arcade::runtime::begin("rom/136001-212.hj7"))
#define cen_212_end (::arcade::runtime::end("rom/136001-212.hj7"))
#define cen_213_start (::arcade::runtime::begin("rom/136001-213.p4"))
#define cen_213_begin (::arcade::runtime::begin("rom/136001-213.p4"))
#define cen_213_end (::arcade::runtime::end("rom/136001-213.p4"))
// Created by Jacob Hodgkins
#include "EmbeddedCentipedeROM.h"
namespace board_centipede {

      
const EmbeddedFile* embeddedCentipedeFiles(std::size_t& count){const EmbeddedFile f_fresh[]={
 {"136001-307.d1",cen_307_start,(std::size_t)(cen_307_end-cen_307_start)}, {"136001-308.e1",cen_308_start,(std::size_t)(cen_308_end-cen_308_start)}, {"136001-309.fh1",cen_309_start,(std::size_t)(cen_309_end-cen_309_start)}, {"136001-310.j1",cen_310_start,(std::size_t)(cen_310_end-cen_310_start)}, {"136001-211.f7",cen_211_start,(std::size_t)(cen_211_end-cen_211_start)}, {"136001-212.hj7",cen_212_start,(std::size_t)(cen_212_end-cen_212_start)}, {"136001-213.p4",cen_213_start,(std::size_t)(cen_213_end-cen_213_start)}};
static thread_local EmbeddedFile f[sizeof(f_fresh)/sizeof(f_fresh[0])];
std::copy(std::begin(f_fresh),std::end(f_fresh),f);count=sizeof(f)/sizeof(f[0]);return f;}
}
