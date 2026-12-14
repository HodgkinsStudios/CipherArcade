#pragma once
#include "../core/Types.h"
#include <map>
#include <string>
#include <vector>

namespace board_mrdo {

struct RomMemoryFile {
    const char* name;
    const u8* data;
    std::size_t size;
};

struct RomFile {
    std::string name;
    std::vector<u8> data;
    u32 crc32;
};

class RomSet {
public:
    RomSet();
    void clear();
    bool loadMemory(const std::vector<RomMemoryFile>& files, const std::string& sourceLabel, std::string& error);
    const RomFile* find(const std::string& name) const;
    bool validateCanonicalMrDo(std::string& error) const;

    std::vector<u8> assembledProgramROM() const;
    std::vector<u8> assembledFgGraphicsROM() const;
    std::vector<u8> assembledBgGraphicsROM() const;
    std::vector<u8> assembledSpriteGraphicsROM() const;
    const RomFile* paletteHighProm() const { return find("u02--2.bin"); }
    const RomFile* paletteLowProm() const { return find("t02--3.bin"); }
    const RomFile* spriteLookupProm() const { return find("f10--1.bin"); }
    const RomFile* timingProm() const { return find("j10--4.bin"); }
    const std::string& sourcePath() const { return source_path_; }

    static u32 crc32(const std::vector<u8>& data);

private:
    static std::string lower(const std::string& s);
    std::map<std::string,RomFile> files_;
    std::string source_path_;
};

} // namespace board_mrdo
