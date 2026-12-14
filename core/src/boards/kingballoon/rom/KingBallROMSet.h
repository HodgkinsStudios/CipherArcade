#pragma once
#include "../core/Types.h"
#include <map>
#include <string>
#include <vector>

namespace board_kingballoon {
class KingBallROMSet {
public:
    void clear();
    void add(const std::string& name, const u8* data, std::size_t size);
    bool validate(std::string& error) const;
    std::vector<u8> programROM() const;
    std::vector<u8> soundROM() const;
    std::vector<u8> graphicsROM() const;
    std::vector<u8> colorPROM() const;
    void setSourcePath(const std::string& s) { source_path_=s; }
    const std::string& sourcePath() const { return source_path_; }
private:
    const std::vector<u8>* get(const char* name) const;
    std::map<std::string,std::vector<u8> > files_;
    std::string source_path_;
};
}
