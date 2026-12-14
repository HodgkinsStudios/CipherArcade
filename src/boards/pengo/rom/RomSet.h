#pragma once

#include "../core/Types.h"
#include <map>
#include <string>
#include <vector>

namespace board_pengo {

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

    bool load(const std::string& path, std::string& error);
    bool loadMemory(const std::vector<RomMemoryFile>& files, const std::string& sourceLabel, std::string& error);
    void clear();

    bool loaded() const { return loaded_; }
    const std::string& sourcePath() const { return source_path_; }
    const std::map<std::string, RomFile>& files() const { return files_; }

    const RomFile* find(const std::string& name) const;

    bool hasCanonicalPengoLayout() const;
    bool validateCanonicalPengo(std::string& error) const;

    std::vector<u8> assembledProgramROM() const;
    std::vector<u8> assembledGraphicsROM() const;

    const RomFile* paletteProm() const;
    const RomFile* colorLookupProm() const;
    const RomFile* waveformProm() const; // pr1635.51
    const RomFile* timingProm() const;   // pr1636.70 (timing PROM; not used by the WSG model)

private:
    bool loadZipWithUnzip(const std::string& path, std::string& error);
    bool loadDirectory(const std::string& path, std::string& error);
    static u32 crc32(const std::vector<u8>& data);

    bool loaded_;
    std::string source_path_;
    std::map<std::string, RomFile> files_;
};

} // namespace board_pengo
