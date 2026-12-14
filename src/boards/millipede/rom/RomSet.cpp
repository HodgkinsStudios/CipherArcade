// Created by Jacob Hodgkins
#include "RomSet.h"
#include <algorithm>
#include <sstream>

namespace board_millipede {
namespace {
std::string lower(std::string s){for(char& c:s)if(c>='A'&&c<='Z')c=static_cast<char>(c-'A'+'a');return s;}
std::string base(const std::string& p){std::size_t x=p.find_last_of("/\\");return x==std::string::npos?p:p.substr(x+1);}
}
RomSet::RomSet():loaded_(false){}
void RomSet::clear(){loaded_=false;source_.clear();files_.clear();}
bool RomSet::loadMemory(const std::vector<RomMemoryFile>& in,const std::string& label,std::string& error){
    clear();
    for(const auto& m:in){
        if(!m.name||!*m.name||(!m.data&&m.size)){error="Invalid embedded ROM entry.";clear();return false;}
        RomFile f;f.name=base(m.name);f.data.assign(m.data,m.data+m.size);f.crc32=crc32(f.data);files_[lower(f.name)]=f;
    }
    loaded_=!files_.empty();source_=label;if(!loaded_){error="Embedded ROM set is empty.";return false;}error.clear();return true;
}
const RomFile* RomSet::find(const std::string& name)const{auto it=files_.find(lower(name));return it==files_.end()?0:&it->second;}

bool RomSet::validateCanonicalMillipede(std::string& error)const{
    struct E{const char* n;std::size_t s;u32 c;};
    static const E e[]={
        {"136013-104.1mn",0x1000,0x40711675u},{"136013-103.1l",0x1000,0xfb01baf2u},
        {"136013-102.1jk",0x1000,0x62e137e0u},{"136013-101.1h",0x1000,0x46752c7du},
        {"136013-107.5r",0x0800,0x68c3437au},{"136013-106.5p",0x0800,0xf4468045u},
        {"136001-213.7e",0x0100,0x6fa3093au}
    };
    for(const auto& x:e){const RomFile* f=find(x.n);if(!f){error=std::string("Missing Millipede ROM: ")+x.n;return false;}
        if(f->data.size()!=x.s){std::ostringstream o;o<<x.n<<" size "<<f->data.size()<<", expected "<<x.s;error=o.str();return false;}
        if(f->crc32!=x.c){std::ostringstream o;o<<x.n<<" CRC32 mismatch (0x"<<std::hex<<f->crc32<<" != 0x"<<x.c<<")";error=o.str();return false;}}
    error.clear();return true;
}
std::vector<u8> RomSet::assembledProgramROM()const{
    static const char* n[]={"136013-104.1mn","136013-103.1l","136013-102.1jk","136013-101.1h"};
    std::vector<u8> out;out.reserve(0x4000);for(const char* s:n){const RomFile* f=find(s);if(!f||f->data.size()!=0x1000)return {};out.insert(out.end(),f->data.begin(),f->data.end());}return out;
}
std::vector<u8> RomSet::assembledGraphicsROM()const{
    const RomFile* a=find("136013-107.5r");const RomFile* b=find("136013-106.5p");if(!a||!b||a->data.size()!=0x800||b->data.size()!=0x800)return {};
    std::vector<u8> out;out.reserve(0x1000);out.insert(out.end(),a->data.begin(),a->data.end());out.insert(out.end(),b->data.begin(),b->data.end());return out;
}
u32 RomSet::crc32(const std::vector<u8>& data){u32 crc=0xffffffffu;for(u8 v:data){crc^=v;for(int i=0;i<8;++i)crc=(crc>>1)^(0xedb88320u&(0u-(crc&1u)));}return ~crc;}
}
