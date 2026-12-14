#include "RomSet.h"
#include <sstream>
namespace board_kungfumaster {
std::string RomSet::lower(const std::string&s){std::string o=s;for(char&c:o)if(c>='A'&&c<='Z')c=char(c-'A'+'a');return o;}
u32 RomSet::crc32(const std::vector<u8>&d){u32 c=0xffffffffu;for(u8 v:d){c^=v;for(int b=0;b<8;++b)c=(c>>1)^(0xedb88320u&(0u-(c&1u)));}return ~c;}
bool RomSet::loadMemory(const std::vector<RomMemoryFile>& f,const std::string&s,std::string&e){files_.clear();source_=s;for(const auto&v:f){if(!v.name||(!v.data&&v.size)){e="Invalid embedded ROM entry";return false;}RomFile r;r.name=v.name;r.data.assign(v.data,v.data+v.size);r.crc32=crc32(r.data);files_[lower(r.name)]=r;}loaded_=true;e.clear();return true;}
const RomFile* RomSet::find(const std::string&n)const{auto i=files_.find(lower(n));return i==files_.end()?nullptr:&i->second;}
bool RomSet::validateKungFuMaster(std::string&e)const{
 struct X{const char*n;std::size_t s;u32 c;};static const X x[]={
 {"a-3e-.bin",0x2000,0x58e87ab0},{"a-3f-.bin",0x2000,0xc81e31ea},{"a-3h-.bin",0x2000,0xd99fb995},{"a-4d-c.bin",0x4000,0x7532918e},{"a-4e-c.bin",0x4000,0xb6e2d083},
 {"b-1l-.bin",0x100,0x35e45021},{"b-1m-.bin",0x100,0x76c05a9c},{"b-1n-.bin",0x100,0x23f06b99},{"b-3m-.bin",0x2000,0xeba0d66b},{"b-3n-.bin",0x2000,0x28a213aa},
 {"b-4a-.bin",0x2000,0x6189d626},{"b-4c-.bin",0x2000,0x01298885},{"b-4d-.bin",0x2000,0x6a70615f},{"b-4e-.bin",0x2000,0xc77b87d4},{"b-4f-.bin",0x2000,0x67745a33},{"b-4h-.bin",0x2000,0x8ac5ed3a},{"b-4k-.bin",0x2000,0x16fb5150},{"b-4l-.bin",0x2000,0xbd1c2261},{"b-4m-.bin",0x2000,0xb16de4f2},{"b-4n-.bin",0x2000,0xd5228df3},
 {"b-5f-.bin",0x20,0x7a601c3d},{"b-6f-.bin",0x100,0x82c20d12},{"g-1f-.bin",0x100,0x964b6495},{"g-1h-.bin",0x100,0x550563e1},{"g-1j-.bin",0x100,0x668e6bca},{"g-4c-a.bin",0x2000,0x6b2cc9c8},{"g-4d-a.bin",0x2000,0xc648f558},{"g-4e-a.bin",0x2000,0xfbe9276e}};
 for(const auto&v:x){const RomFile*f=find(v.n);if(!f){e=std::string("Missing Kung-Fu Master ROM: ")+v.n;return false;}if(f->data.size()!=v.s||f->crc32!=v.c){std::ostringstream o;o<<v.n<<" failed validation (size/CRC mismatch)";e=o.str();return false;}}
 e.clear();return true;
}
static void append(std::vector<u8>&o,const RomFile*f){if(f)o.insert(o.end(),f->data.begin(),f->data.end());}
std::vector<u8> RomSet::mainProgram()const{std::vector<u8>o;append(o,find("a-4e-c.bin"));append(o,find("a-4d-c.bin"));return o;}
std::vector<u8> RomSet::soundRegion()const{std::vector<u8>o(0x10000,0xff);auto put=[&](const char*n,int a){auto f=find(n);if(f)for(std::size_t i=0;i<f->data.size();++i)o[a+i]=f->data[i];};put("a-3e-.bin",0xa000);put("a-3f-.bin",0xc000);put("a-3h-.bin",0xe000);return o;}
std::vector<u8> RomSet::tileGraphics()const{std::vector<u8>o;append(o,find("g-4c-a.bin"));append(o,find("g-4d-a.bin"));append(o,find("g-4e-a.bin"));return o;}
std::vector<u8> RomSet::spriteGraphics()const{std::vector<u8>o;const char*n[]={"b-4k-.bin","b-4f-.bin","b-4l-.bin","b-4h-.bin","b-3n-.bin","b-4n-.bin","b-4m-.bin","b-3m-.bin","b-4c-.bin","b-4e-.bin","b-4d-.bin","b-4a-.bin"};for(auto s:n)append(o,find(s));return o;}
std::vector<u8> RomSet::spriteColorProms()const{std::vector<u8>o;append(o,find("b-1m-.bin"));append(o,find("b-1n-.bin"));append(o,find("b-1l-.bin"));return o;}
std::vector<u8> RomSet::tileColorProms()const{std::vector<u8>o;append(o,find("g-1j-.bin"));append(o,find("g-1f-.bin"));append(o,find("g-1h-.bin"));return o;}
}
