// Created by Jacob Hodgkins
#pragma once
#include "../core/Types.h"
#include <array>
#include <string>
namespace board_centipede { class RomSet {public: bool loadEmbedded(std::string& error); const std::array<u8,8192>& program()const{return program_;} const std::array<u8,4096>& graphics()const{return graphics_;} const std::array<u8,256>& prom()const{return prom_;} private:std::array<u8,8192> program_{};std::array<u8,4096> graphics_{};std::array<u8,256> prom_{};}; }
