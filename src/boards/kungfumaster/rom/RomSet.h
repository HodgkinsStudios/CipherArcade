#pragma once
#include "../core/Types.h"
#include <map>
#include <string>
#include <vector>
namespace board_kungfumaster {
struct RomMemoryFile { const char* name; const u8* data; std::size_t size; };
struct RomFile { std::string name; std::vector<u8> data; u32 crc32; };
class RomSet {
public:
 RomSet():loaded_(false){}
 bool loadMemory(const std::vector<RomMemoryFile>& files,const std::string& source,std::string& error);
 const RomFile* find(const std::string& name)const;
 bool validateKungFuMaster(std::string& error)const;
 std::vector<u8> mainProgram()const; std::vector<u8> soundRegion()const; std::vector<u8> tileGraphics()const; std::vector<u8> spriteGraphics()const;
 std::vector<u8> tileColorProms()const; std::vector<u8> spriteColorProms()const;
 const RomFile* spriteHeightProm()const{return find("b-5f-.bin");}
 const RomFile* timingProm()const{return find("b-6f-.bin");}
 const std::string& sourcePath()const{return source_;}
private:
 static u32 crc32(const std::vector<u8>&); static std::string lower(const std::string&);
 bool loaded_;std::string source_;std::map<std::string,RomFile> files_;
};
}
