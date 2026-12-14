#pragma once

#include <string>

namespace board_mspacman {

class Emulator;

class SaveStateFile {
public:
    static bool save(const Emulator& emulator, const std::string& path, std::string& error);
    static bool load(Emulator& emulator, const std::string& path, std::string& error);
};

} // namespace board_mspacman
