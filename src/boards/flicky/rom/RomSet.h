#pragma once
#include "../core/Types.h"
#include <cstddef>
#include <string>
#include <vector>
namespace board_flicky {
struct RomMemoryFile { const char* name; const unsigned char* data; std::size_t size; };
class RomSet {
public:
    bool loadMemory(const std::vector<RomMemoryFile>& files, const std::string& source, std::string& error);
    bool complete() const;
    const std::vector<u8>& mainEncrypted() const { return main_; }
    const std::vector<u8>& sound() const { return sound_; }
    const std::vector<u8>& tiles() const { return tiles_; }
    const std::vector<u8>& sprites() const { return sprites_; }
    const std::vector<u8>& lookup() const { return lookup_; }
    const std::string& sourcePath() const { return source_; }
private:
    std::vector<u8> main_, sound_, tiles_, sprites_, lookup_;
    std::string source_;
};
}
