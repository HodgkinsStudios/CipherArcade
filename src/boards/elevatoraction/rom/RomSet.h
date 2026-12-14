#pragma once

#include "../core/Types.h"
#include <cstddef>
#include <map>
#include <string>
#include <vector>

namespace board_elevatoraction {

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
    bool validateElevatorAction(std::string& error) const;

    std::vector<u8> assembledMainROM() const;
    std::vector<u8> assembledAudioROM() const;
    std::vector<u8> assembledGraphicsROM() const;
    std::vector<u8> mcuROM() const;
    std::vector<u8> priorityPROM() const;

    const std::string& sourcePath() const { return source_path_; }
    bool loaded() const { return loaded_; }

    static u32 crc32(const std::vector<u8>& data);

private:
    static std::string lower(const std::string& s);
    bool loaded_;
    std::string source_path_;
    std::map<std::string, RomFile> files_;
};

} // namespace board_elevatoraction
