#include "KingBallROMSet.h"
#include <sstream>
namespace board_kingballoon {
void KingBallROMSet::clear(){ files_.clear(); source_path_.clear(); }
void KingBallROMSet::add(const std::string& name,const u8* data,std::size_t size){ files_[name]=std::vector<u8>(data,data+size); }
const std::vector<u8>* KingBallROMSet::get(const char* n) const { auto it=files_.find(n); return it==files_.end()?0:&it->second; }
bool KingBallROMSet::validate(std::string& error) const {
    struct E{const char* n;std::size_t s;};
    static const E req[]={{"prg1.7f",4096},{"prg2.7j",4096},{"prg3.7l",2048},{"kbe1.ic4",2048},{"kbe2.ic5",2048},{"kbe3.ic6",2048},{"kbe2.ic7",2048},{"chg1.1h",2048},{"chg2.1k",2048},{"kb2-1",32}};
    for(const E& e:req){ const std::vector<u8>* p=get(e.n); if(!p||p->size()!=e.s){ std::ostringstream o;o<<"Embedded King & Balloon ROM set missing/wrong size: "<<e.n;error=o.str();return false; } }
    error.clear(); return true;
}
std::vector<u8> KingBallROMSet::programROM() const {
    std::vector<u8> r(0x4000,0xff); std::size_t pos=0;
    const char* n[]={"prg1.7f","prg2.7j","prg3.7l"};
    for(const char* s:n){const auto* p=get(s); if(p){for(std::size_t i=0;i<p->size()&&pos+i<r.size();++i)r[pos+i]=(*p)[i];pos+=p->size();}}
    return r;
}
std::vector<u8> KingBallROMSet::soundROM() const {
    std::vector<u8> r(0x2000,0xff); const char* n[]={"kbe1.ic4","kbe2.ic5","kbe3.ic6","kbe2.ic7"};
    for(int j=0;j<4;++j){const auto* p=get(n[j]); if(p) for(std::size_t i=0;i<p->size();++i)r[j*0x800+i]=(*p)[i];}
    return r;
}
std::vector<u8> KingBallROMSet::graphicsROM() const {
    std::vector<u8> r(0x2000,0xff); const auto* a=get("chg1.1h"); const auto* b=get("chg2.1k");
    if(a){for(std::size_t i=0;i<a->size();++i){r[i]=(*a)[i];r[0x800+i]=(*a)[i];}}
    if(b){for(std::size_t i=0;i<b->size();++i){r[0x1000+i]=(*b)[i];r[0x1800+i]=(*b)[i];}}
    return r;
}
std::vector<u8> KingBallROMSet::colorPROM() const { const auto* p=get("kb2-1"); return p?*p:std::vector<u8>(); }
}
