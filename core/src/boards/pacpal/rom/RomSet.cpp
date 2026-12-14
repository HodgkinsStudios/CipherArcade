// Created by Jacob Hodgkins
#include "RomSet.h"
#include "EmbeddedPacNPalROM.h"
#include <algorithm>
#include <cstring>
#include <sstream>
namespace board_pacpal {
namespace {
u32 crc32(const u8* p,std::size_t n){u32 c=0xffffffffu;for(std::size_t i=0;i<n;++i){c^=p[i];for(int b=0;b<8;++b)c=(c>>1)^((c&1)?0xedb88320u:0);}return ~c;}
const EmbeddedRomFile* findFile(const EmbeddedRomFile*f,std::size_t n,const char*name){for(std::size_t i=0;i<n;++i)if(std::strcmp(f[i].name,name)==0)return &f[i];return 0;}
bool cp(const EmbeddedRomFile*f,std::size_t n,const char*name,u8*dst,std::size_t need,std::string&err){const EmbeddedRomFile*x=findFile(f,n,name);if(!x){err=std::string("Missing embedded ROM: ")+name;return false;}if(x->size!=need){std::ostringstream s;s<<name<<" size mismatch: "<<x->size<<" != "<<need;err=s.str();return false;}const u32 got=crc32(x->data,x->size);if(got!=x->crc32){std::ostringstream s;s<<name<<" CRC32 mismatch: got "<<std::hex<<got<<" expected "<<x->crc32;err=s.str();return false;}std::copy(x->data,x->data+need,dst);return true;}
}
RomSet::RomSet(){main_.fill(0xff);sub_.fill(0xff);}
bool RomSet::loadEmbedded(std::string&error){
 error.clear();main_.fill(0xff);sub_.fill(0xff);std::size_t n=0;const EmbeddedRomFile*f=embeddedPacNPalFiles(n);
 if(!cp(f,n,"pap1-3b.1d",&main_[0xa000],0x2000,error)||
    !cp(f,n,"pap1-2b.1c",&main_[0xc000],0x2000,error)||
    !cp(f,n,"pap3-1.1b",&main_[0xe000],0x2000,error)||
    !cp(f,n,"pap1-4.1k",&sub_[0xf000],0x1000,error))return false;
 tiles_.resize(0x1000);sprites_.resize(0x2000);palette_.resize(0x20);char_lut_.resize(0x100);sprite_lut_.resize(0x100);waveform_.resize(0x100);
 return cp(f,n,"pap1-6.3c",tiles_.data(),0x1000,error)&&
        cp(f,n,"pap1-5.3f",sprites_.data(),0x2000,error)&&
        cp(f,n,"pap1-6.4c",palette_.data(),0x20,error)&&
        cp(f,n,"pap1-5.4e",char_lut_.data(),0x100,error)&&
        cp(f,n,"pap1-4.3l",sprite_lut_.data(),0x100,error)&&
        cp(f,n,"pap1-3.3m",waveform_.data(),0x100,error);
}
}
