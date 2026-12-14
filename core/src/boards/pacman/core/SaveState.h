#pragma once

#include <string>

namespace pacman_core {

class Emulator;

class SaveStateFile {
public:
    static bool save(const Emulator& emulator, const std::string& path, std::string& error);
    static bool load(Emulator& emulator, const std::string& path, std::string& error);
};

} // namespace pacman_core
