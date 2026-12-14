#include "SaintDragonRomSet.h"
namespace board_saintdragon {
bool SaintDragonRomSet::valid(std::string& error) const {
    struct R { const char* n; const std::vector<u8>* v; std::size_t s; } r[] = {
        {"maincpu",&maincpu,0x80000},{"audiocpu",&audiocpu,0x20000},
        {"scroll1",&scroll1,0x80000},{"scroll2",&scroll2,0x80000},{"scroll3",&scroll3,0x20000},
        {"sprites",&sprites,0x80000},{"oki1",&oki1,0x40000},{"oki2",&oki2,0x40000},{"priority PROM",&priorityProm,0x200}};
    for (const auto& x:r) if (x.v->size()!=x.s) { error=std::string("Invalid embedded ")+x.n+" region size"; return false; }
    error.clear(); return true;
}
}
