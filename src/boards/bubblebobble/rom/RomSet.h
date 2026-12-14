#pragma once
#include "../core/Types.h"
#include <map>
#include <string>
#include <vector>
namespace board_bubblebobble {
struct RomMemoryFile { const char* name; const u8* data; std::size_t size; };
struct RomFile { std::string name; std::vector<u8> data; u32 crc32; };
class RomSet {
public:
    RomSet();
    bool load(const std::string& path, std::string& error);
    bool loadMemory(const std::vector<RomMemoryFile>& files, const std::string& sourceLabel, std::string& error);
    void clear();
    bool loaded() const { return loaded_; }
    const std::string& sourcePath() const { return source_path_; }
    const std::map<std::string,RomFile>& files() const { return files_; }
    const RomFile* find(const std::string& name) const;
    bool validateCanonicalBubbleBobble(std::string& error) const;
    std::vector<u8> assembledProgramROM() const; // 0x30000 main region
    std::vector<u8> assembledGraphicsROM() const; // 0x80000, ROMREGION_INVERT applied
    const RomFile* subCpuROM() const { return find("a78-08.37"); }
    const RomFile* soundCpuROM() const { return find("a78-07.46"); }
    const RomFile* mcuROM() const { return find("a78-01.17"); }
    const RomFile* videoProm() const { return find("a71-25.41"); }
private:
    bool loadZipWithUnzip(const std::string& path, std::string& error);
    bool loadDirectory(const std::string& path, std::string& error);
    static u32 crc32(const std::vector<u8>& data);
    bool loaded_; std::string source_path_; std::map<std::string,RomFile> files_;
};
}
