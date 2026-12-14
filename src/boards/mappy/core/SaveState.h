// Created by Jacob Hodgkins
#pragma once
#include <string>
namespace board_mappy {
class Emulator;
class SaveStateFile {
public:
    static bool save(const Emulator& emulator, const std::string& path, std::string& error);
    static bool load(Emulator& emulator, const std::string& path, std::string& error);
};
} // namespace board_mappy
