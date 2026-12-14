#include "RomSet.h"
#include <algorithm>
#include <cctype>
#include <sstream>

namespace board_mrdo {

RomSet::RomSet() {}
void RomSet::clear() { files_.clear(); source_path_.clear(); }

std::string RomSet::lower(const std::string& s) {
    std::string out=s;
    for (std::size_t i=0;i<out.size();++i) out[i]=static_cast<char>(std::tolower(static_cast<unsigned char>(out[i])));
    return out;
}

bool RomSet::loadMemory(const std::vector<RomMemoryFile>& files, const std::string& sourceLabel, std::string& error) {
    clear();
    for (std::size_t i=0;i<files.size();++i) {
        if (!files[i].name || !files[i].data || files[i].size==0) { error="Invalid embedded ROM entry."; clear(); return false; }
        RomFile rf;
        rf.name=files[i].name;
        rf.data.assign(files[i].data, files[i].data+files[i].size);
        rf.crc32=crc32(rf.data);
        files_[lower(rf.name)]=rf;
    }
    source_path_=sourceLabel;
    error.clear();
    return true;
}

const RomFile* RomSet::find(const std::string& name) const {
    std::map<std::string,RomFile>::const_iterator it=files_.find(lower(name));
    return it==files_.end()?0:&it->second;
}

bool RomSet::validateCanonicalMrDo(std::string& error) const {
    struct Expected { const char* name; std::size_t size; u32 crc; };
    static const Expected expected[] = {
        {"a4-01.bin",0x2000,0x03dcfba2u},{"c4-02.bin",0x2000,0x0ecdd39cu},
        {"e4-03.bin",0x2000,0x358f5dc2u},{"f4-04.bin",0x2000,0xf4190cfcu},
        {"s8-09.bin",0x1000,0xaa80c5b6u},{"u8-10.bin",0x1000,0xd20ec85bu},
        {"r8-08.bin",0x1000,0xdbdc9ffau},{"n8-07.bin",0x1000,0x4b9973dbu},
        {"h5-05.bin",0x1000,0xe1218cc5u},{"k5-06.bin",0x1000,0xb1f68b04u},
        {"u02--2.bin",0x20,0x238a65d7u},{"t02--3.bin",0x20,0xae263dc0u},
        {"f10--1.bin",0x20,0x16ee4ca2u},{"j10--4.bin",0x20,0xff7fe284u}
    };
    for (std::size_t i=0;i<sizeof(expected)/sizeof(expected[0]);++i) {
        const RomFile* f=find(expected[i].name);
        if (!f) { error=std::string("Missing Mr. Do! ROM: ")+expected[i].name; return false; }
        if (f->data.size()!=expected[i].size) {
            std::ostringstream ss; ss<<expected[i].name<<" has size "<<f->data.size()<<", expected "<<expected[i].size; error=ss.str(); return false;
        }
        if (f->crc32!=expected[i].crc) {
            std::ostringstream ss; ss<<expected[i].name<<" CRC32 mismatch: loaded 0x"<<std::hex<<f->crc32<<", expected 0x"<<expected[i].crc; error=ss.str(); return false;
        }
    }
    error.clear();
    return true;
}

static std::vector<u8> join(const RomSet& set, const char* a, const char* b) {
    std::vector<u8> out;
    const RomFile* fa=set.find(a); const RomFile* fb=set.find(b);
    if (!fa||!fb) return out;
    out.insert(out.end(),fa->data.begin(),fa->data.end());
    out.insert(out.end(),fb->data.begin(),fb->data.end());
    return out;
}

std::vector<u8> RomSet::assembledProgramROM() const {
    static const char* names[]={"a4-01.bin","c4-02.bin","e4-03.bin","f4-04.bin"};
    std::vector<u8> out;
    for(int i=0;i<4;++i){ const RomFile* f=find(names[i]); if(!f) return std::vector<u8>(); out.insert(out.end(),f->data.begin(),f->data.end()); }
    return out;
}
std::vector<u8> RomSet::assembledFgGraphicsROM() const { return join(*this,"s8-09.bin","u8-10.bin"); }
std::vector<u8> RomSet::assembledBgGraphicsROM() const { return join(*this,"r8-08.bin","n8-07.bin"); }
std::vector<u8> RomSet::assembledSpriteGraphicsROM() const { return join(*this,"h5-05.bin","k5-06.bin"); }

u32 RomSet::crc32(const std::vector<u8>& data) {
    u32 crc=0xffffffffu;
    for(std::size_t i=0;i<data.size();++i){ crc^=data[i]; for(int b=0;b<8;++b) crc=(crc>>1)^(0xedb88320u & (0u-(crc&1u))); }
    return ~crc;
}

} // namespace board_mrdo
