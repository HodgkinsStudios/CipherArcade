#include "RomSet.h"
#include "EmbeddedQixROM.h"
#include <cstring>
namespace board_qix{
RomSet::RomSet(){main_.fill(0xff);video_.fill(0xff);audio_.fill(0xff);}
bool RomSet::loadEmbedded(std::string& err){main_.fill(0xff);video_.fill(0xff);audio_.fill(0xff);std::size_t n=0;auto r=embeddedQixRoms(n);struct M{const char*n;int cpu;u16 a;};static const M map[]={
{"qq12_rev2.u12",0,0xc000},{"qq13_rev2.u13",0,0xc800},{"qq14_rev2.u14",0,0xd000},{"qq15_rev2.u15",0,0xd800},{"qq16_rev2.u16",0,0xe000},{"qq17_rev2.u17",0,0xe800},{"qq18_rev2.u18",0,0xf000},{"qq19_rev2.u19",0,0xf800},
{"qq4_rev2.u4",1,0xc800},{"qq5_rev2.u5",1,0xd000},{"qq6_rev2.u6",1,0xd800},{"qq7_rev2.u7",1,0xe000},{"qq8_rev2.u8",1,0xe800},{"qq9_rev2.u9",1,0xf000},{"qq10_rev2.u10",1,0xf800},{"qq27.u27",2,0xf800}};
for(const auto&m:map){const EmbeddedRomFile*f=nullptr;for(size_t i=0;i<n;i++)if(std::strcmp(r[i].name,m.n)==0){f=&r[i];break;}if(!f||f->size!=0x800){err=std::string("Missing/invalid embedded ROM: ")+m.n;return false;}auto&dst=m.cpu==0?main_:(m.cpu==1?video_:audio_);std::memcpy(&dst[m.a],f->data,f->size);}return true;}
}
