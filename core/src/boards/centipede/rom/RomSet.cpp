// Created by Jacob Hodgkins
#include "RomSet.h"
#include "EmbeddedCentipedeROM.h"
#include <cstring>
#include <sstream>
namespace board_centipede {
static u32 crc32(const u8* p,std::size_t n){u32 c=0xffffffffu;for(std::size_t i=0;i<n;++i){c^=p[i];for(int b=0;b<8;++b)c=(c>>1)^((c&1)?0xedb88320u:0);}return c^0xffffffffu;}
struct Need{const char*n;std::size_t size;u32 crc;};
bool RomSet::loadEmbedded(std::string& error){static const Need needs[]={
 {"136001-307.d1",0x800,0x5ab0d9de},{"136001-308.e1",0x800,0x4c07fd3e},{"136001-309.fh1",0x800,0xff69b424},{"136001-310.j1",0x800,0x44e40fa4},{"136001-211.f7",0x800,0x880acfb9},{"136001-212.hj7",0x800,0xb1397029},{"136001-213.p4",0x100,0x6fa3093a}};
 std::size_t cnt=0;const EmbeddedFile* f=embeddedCentipedeFiles(cnt);if(cnt!=7){error="Embedded Centipede file table is incomplete";return false;}int prog=0,gfx=0;for(const Need& need:needs){const EmbeddedFile* hit=nullptr;for(std::size_t i=0;i<cnt;++i)if(std::strcmp(f[i].name,need.n)==0){hit=&f[i];break;}if(!hit){error=std::string("Missing embedded ROM: ")+need.n;return false;}u32 c=crc32(hit->data,hit->size);if(hit->size!=need.size||c!=need.crc){std::ostringstream ss;ss<<"ROM mismatch for "<<need.n<<" (size "<<hit->size<<", CRC32 0x"<<std::hex<<c<<")";error=ss.str();return false;}if(need.size==0x800&&prog<4){std::memcpy(program_.data()+prog*0x800,hit->data,0x800);++prog;}else if(need.size==0x800&&gfx<2){std::memcpy(graphics_.data()+gfx*0x800,hit->data,0x800);++gfx;}else if(need.size==0x100)std::memcpy(prom_.data(),hit->data,0x100);}error.clear();return true;}
}
