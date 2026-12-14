#include "RomSet.h"
#include <algorithm>
#include <cstring>
#include <map>

namespace board_scramble {
RomSet::RomSet() { main_rom_.fill(0xff); sound_rom_.fill(0xff); gfx_rom_.fill(0xff); color_prom_.fill(0); }

bool RomSet::loadMemory(const std::vector<RomMemoryFile>& files, std::string& error) {
    std::map<std::string,RomMemoryFile> m;
    for (const auto& f: files) m[f.name]=f;
    struct Need { const char* n; std::size_t size; };
    static const Need need[] = {
        {"s1.2d",0x800},{"s2.2e",0x800},{"s3.2f",0x800},{"s4.2h",0x800},
        {"s5.2j",0x800},{"s6.2l",0x800},{"s7.2m",0x800},{"s8.2p",0x800},
        {"ot1.5c",0x800},{"ot2.5d",0x800},{"ot3.5e",0x800},
        {"c1.5h",0x800},{"c2.5f",0x800},{"c01s.6e",0x20}
    };
    for (const auto& n: need) {
        auto it=m.find(n.n);
        if (it==m.end()) { error=std::string("missing embedded ROM ")+n.n; return false; }
        if (it->second.size!=n.size) { error=std::string("wrong size for ")+n.n; return false; }
    }
    for (int i=0;i<8;++i) {
        const std::string n = std::string("s") + char('1'+i) + (i==0?".2d":i==1?".2e":i==2?".2f":i==3?".2h":i==4?".2j":i==5?".2l":i==6?".2m":".2p");
        std::memcpy(main_rom_.data()+i*0x800,m[n].data,0x800);
    }
    std::memcpy(sound_rom_.data()+0x0000,m["ot1.5c"].data,0x800);
    std::memcpy(sound_rom_.data()+0x0800,m["ot2.5d"].data,0x800);
    std::memcpy(sound_rom_.data()+0x1000,m["ot3.5e"].data,0x800);
    std::memcpy(gfx_rom_.data()+0x000,m["c2.5f"].data,0x800);
    std::memcpy(gfx_rom_.data()+0x800,m["c1.5h"].data,0x800);
    std::memcpy(color_prom_.data(),m["c01s.6e"].data,0x20);
    error.clear();
    return true;
}
} // namespace board_scramble
