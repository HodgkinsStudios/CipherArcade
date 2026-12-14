#pragma once
#include <string>
namespace board_digdug { class Emulator; class SaveStateFile { public: static bool save(const Emulator&,const std::string&,std::string&); static bool load(Emulator&,const std::string&,std::string&); }; }
