#pragma once
#include "../core/Types.h"
#include <map>
#include <string>
#include <vector>
namespace board_mariobros {
struct RomMemoryFile { const char* name; const u8* data; std::size_t size; };
struct RomFile { std::string name; std::vector<u8> data; u32 crc32; };
class RomSet {
public:
    RomSet();
    void clear();
    bool loadMemory(const std::vector<RomMemoryFile>& files,const std::string& label,std::string& error);
    const RomFile* find(const std::string& name) const;
    bool validateMarioF(std::string& error) const;
    std::vector<u8> assembledProgramROM() const;
    std::vector<u8> assembledCharROM() const;
    std::vector<u8> assembledSpriteROM() const;
    const RomFile* palettePROM() const { return find("tma1-c-4p_1.4p"); }
    const RomFile* decoderPROM() const { return find("tma1-c-5p.5p"); }
    const RomFile* soundROM() const { return find("tma1-c-6k_e.6k"); }
    bool loaded() const { return loaded_; }
    const std::string& sourcePath() const { return source_; }
private:
    static u32 crc32(const std::vector<u8>& data);
    static std::string lower(const std::string& s);
    bool loaded_; std::string source_; std::map<std::string,RomFile> files_;
};
bool loadEmbeddedMarioROM(RomSet& romSet,std::string& error);
}
