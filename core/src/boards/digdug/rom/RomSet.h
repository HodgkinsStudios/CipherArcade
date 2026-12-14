#pragma once
#include "../core/Types.h"
#include <map>
#include <string>
#include <vector>

namespace board_digdug {
struct RomMemoryFile { const char* name; const u8* data; std::size_t size; };
struct RomFile { std::string name; std::vector<u8> data; u32 crc32; };

class RomSet {
public:
    RomSet();
    void clear();
    bool load(const std::string& path,std::string& error);
    bool loadMemory(const std::vector<RomMemoryFile>& files,const std::string& source,std::string& error);
    bool loaded() const{return loaded_;}
    const std::string& sourcePath() const{return source_;}
    const RomFile* find(const std::string& name) const;
    bool validateCanonicalDigDug(std::string& error) const;

    std::vector<u8> mainProgramROM() const;
    std::vector<u8> subProgramROM() const;
    std::vector<u8> soundProgramROM() const;
    std::vector<u8> characterROM() const;
    std::vector<u8> spriteROM() const;
    std::vector<u8> backgroundROM() const;
    std::vector<u8> backgroundMapROM() const;
    const RomFile* paletteProm() const{return find("136007.113");}
    const RomFile* spriteLookupProm() const{return find("136007.111");}
    const RomFile* backgroundLookupProm() const{return find("136007.112");}
    const RomFile* waveformProm() const{return find("136007.110");}
    const RomFile* timingProm() const{return find("136007.109");}
private:
    bool loadDirectory(const std::string&,std::string&);
    bool loadZip(const std::string&,std::string&);
    static u32 crc32(const std::vector<u8>&);
    bool loaded_; std::string source_; std::map<std::string,RomFile> files_;
};
}
