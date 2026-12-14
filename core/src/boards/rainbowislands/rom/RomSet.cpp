#include "RomSet.h"
#include "EmbeddedRainbowROM.h"
#include <algorithm>
#include <cstring>
#include <map>
namespace board_rainbowislands {
namespace {
const EmbeddedRomFile* get(const std::map<std::string,const EmbeddedRomFile*>& m,const char* n){auto i=m.find(n);return i==m.end()?0:i->second;}
void interleave(std::vector<u8>& dst,std::size_t base,const EmbeddedRomFile* a,const EmbeddedRomFile* b){for(std::size_t i=0;i<a->size;i++){dst[base+i*2]=a->data[i];dst[base+i*2+1]=b->data[i];}}
}
bool RainbowRomSet::load(std::string& error){
 error.clear(); std::map<std::string,const EmbeddedRomFile*> m;
 auto files=rainbowFiles();for(std::size_t i=0;i<kEmbeddedRainbowFileCount;i++)m[files[i].name]=&files[i];
 const char* req[]={"b22-01.2","b22-02.5","b22-03.23","b22-04.24","b22-08-1.21","b22-09-1.22","b22-10-1.19","b22-11-1.20","b22-12.7","b22-13.6","b22-14.43"};
 for(auto n:req) if(!get(m,n)){error=std::string("Missing embedded ROM: ")+n;return false;}
 main_.assign(0x80000,0xff);
 interleave(main_,0x00000,get(m,"b22-10-1.19"),get(m,"b22-11-1.20"));
 interleave(main_,0x20000,get(m,"b22-08-1.21"),get(m,"b22-09-1.22"));
 interleave(main_,0x40000,get(m,"b22-03.23"),get(m,"b22-04.24"));
 sound_.assign(0x1c000,0xff); auto s=get(m,"b22-14.43");
 std::memcpy(&sound_[0],s->data,0x4000); std::memcpy(&sound_[0x10000],s->data+0x4000,0xc000);
 // Current MAME describes these regions with ROM_LOAD16_WORD_SWAP plus the generic
 // packed-MSB decoder. We intentionally keep the user ROM bytes raw here because
 // RainbowVideo uses the older equivalent bit-offset layout; applying both a word
 // swap and that layout would double-swap every pair and corrupt the graphics.
 auto t=get(m,"b22-01.2"); tiles_.assign(t->data,t->data+t->size);
 auto sp=get(m,"b22-02.5"); sprites_.assign(0xa0000,0); std::memcpy(&sprites_[0],sp->data,sp->size);
 // Current PCB/MAME mapping: b22-13.6 occupies the even byte lane at
 // 0x80000 and b22-12.7 the odd byte lane at 0x80001. Keeping these lanes
 // correct matters for the upper PC090OJ sprite-code range.
 auto even=get(m,"b22-13.6"), odd=get(m,"b22-12.7");
 for(std::size_t i=0;i<0x10000;i++){sprites_[0x80000+i*2]=even->data[i];sprites_[0x80001+i*2]=odd->data[i];}
 return true;
}
}
