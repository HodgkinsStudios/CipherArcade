// Created by Jacob Hodgkins
#pragma once
#include "../core/Types.h"
#include <map>
#include <string>
#include <vector>

namespace board_millipede {
struct RomMemoryFile { const char* name; const u8* data; std::size_t size; };
struct RomFile { std::string name; std::vector<u8> data; u32 crc32=0; };

class RomSet {
public:
    RomSet();
    void clear();
    bool loadMemory(const std::vector<RomMemoryFile>& files,const std::string& sourceLabel,std::string& error);
    bool loaded()const{return loaded_;}
    const RomFile* find(const std::string& name)const;
    bool validateCanonicalMillipede(std::string& error)const;
    std::vector<u8> assembledProgramROM()const;
    std::vector<u8> assembledGraphicsROM()const;
    const RomFile* syncProm()const{return find("136001-213.7e");}
private:
    static u32 crc32(const std::vector<u8>& data);
    bool loaded_;
    std::string source_;
    std::map<std::string,RomFile> files_;
};
}
