#include "RomSet.h"
#include <algorithm>
#include <cstring>
namespace board_flicky {
namespace {
const RomMemoryFile* findFile(const std::vector<RomMemoryFile>& files, const char* name) {
    for (std::size_t i=0;i<files.size();++i) if (files[i].name && std::strcmp(files[i].name,name)==0) return &files[i];
    return 0;
}
bool appendExact(std::vector<u8>& dst, const std::vector<RomMemoryFile>& files, const char* name, std::size_t size, std::string& error) {
    const RomMemoryFile* f=findFile(files,name);
    if(!f){ error=std::string("Missing ROM: ")+name; return false; }
    if(f->size!=size){ error=std::string("Wrong ROM size: ")+name; return false; }
    dst.insert(dst.end(), f->data, f->data+f->size); return true;
}
}
bool RomSet::loadMemory(const std::vector<RomMemoryFile>& f,const std::string& source,std::string& error){
    main_.clear(); sound_.clear(); tiles_.clear(); sprites_.clear(); lookup_.clear();
    if(!appendExact(main_,f,"epr5978a.116",0x4000,error) || !appendExact(main_,f,"epr5979a.109",0x4000,error)) return false;
    if(!appendExact(sound_,f,"epr-5869.120",0x2000,error)) return false;
    const char* tileNames[]={"epr-5868.62","epr-5867.61","epr-5866.64","epr-5865.63","epr-5864.66","epr-5863.65"};
    for(int i=0;i<6;++i) if(!appendExact(tiles_,f,tileNames[i],0x2000,error)) return false;
    if(!appendExact(sprites_,f,"epr-5855.117",0x4000,error) || !appendExact(sprites_,f,"epr-5856.110",0x4000,error)) return false;
    if(!appendExact(lookup_,f,"pr-5317.76",0x0100,error)) return false;
    source_=source; error.clear(); return true;
}
bool RomSet::complete() const { return main_.size()==0x8000 && sound_.size()==0x2000 && tiles_.size()==0xc000 && sprites_.size()==0x8000 && lookup_.size()==0x100; }
}
