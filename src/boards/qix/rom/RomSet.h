#pragma once
#include "../core/Types.h"
#include <array>
#include <string>
namespace board_qix{
class RomSet{public:RomSet();bool loadEmbedded(std::string& err);const std::array<u8,65536>& main()const{return main_;}const std::array<u8,65536>& video()const{return video_;}const std::array<u8,65536>& audio()const{return audio_;}
private:std::array<u8,65536> main_,video_,audio_;};}
