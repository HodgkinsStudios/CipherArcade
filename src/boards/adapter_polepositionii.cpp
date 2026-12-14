#include "../arcade.hpp"
#include "../runtime_rom.hpp"
#include "polepositionii/core/Emulator.h"
#include "polepositionii/core/Timing.h"
#include <stdexcept>
#include <algorithm>
#include <filesystem>
#include <fstream>
namespace arcade {
struct Adapter_polepositionii final : Machine {
 RomSet data; board_polepositionii::Emulator e; board_polepositionii::u64 cursor=0;
 explicit Adapter_polepositionii(const RomSet& r):data(r){ runtime::Scope scope(data);std::string error;if(!e.loadEmbeddedRomSet(error))throw std::runtime_error(error); }
 bool persistent()const override{return true;}
 void loadPersistent(const std::string& path)override{if(!std::filesystem::exists(path))return;auto& nv=e.bus().nvram();std::ifstream f(path,std::ios::binary);f.read(reinterpret_cast<char*>(nv.data()),nv.size());if(!f||f.peek()!=EOF)throw std::runtime_error("Invalid racing NVRAM");}
 void savePersistent(const std::string& path)override{auto& nv=e.bus().nvram();auto tmp=path+".tmp";std::ofstream f(tmp,std::ios::binary);f.write(reinterpret_cast<const char*>(nv.data()),nv.size());f.close();if(!f)throw std::runtime_error("Cannot save racing NVRAM");std::filesystem::rename(tmp,path);}
 void reset() override {e.reset();cursor=0;audio();}
 void frame() override {e.runFrame();}
 void input(const Players& p) override {auto& s=e.input().state();s.p1_up=p[0].up;s.p1_down=p[0].down;s.p1_left=p[0].left;s.p1_right=p[0].right;s.coin1=p[0].coin;s.start1=p[0].start;s.p2_up=p[1].up;s.p2_down=p[1].down;s.p2_left=p[1].left;s.p2_right=p[1].right;s.coin2=p[1].coin;s.start2=p[1].start;auto pedal=[](int v){return static_cast<uint8_t>(std::clamp((v-2048)*144/(32767-2048),0,144));};e.input().setAnalogDriving(p[0].steeringValid,p[0].steering,p[0].acceleratorValid,pedal(p[0].accelerator),p[0].brakeValid,pedal(p[0].brake));}
 const std::vector<uint32_t>& pixels() const override {return e.video().framebuffer();}
 int width() const override {return board_polepositionii::PolePositionVideo::NativeWidth;}
 int height() const override {return board_polepositionii::PolePositionVideo::NativeHeight;}
 double hz() const override {return board_polepositionii::PolePositionTiming::frameRateHz();}
 int audioChannels()const override{return 2;}
 int audioRate() const override {return 192000;}
 std::vector<int16_t> audio() override {std::vector<int16_t> a;board_polepositionii::u64 n=0;e.audio().copySamplesSince(cursor,a,n);cursor=n;return a;}
};
std::unique_ptr<Machine> make_polepositionii(const RomSet& r){return std::make_unique<Adapter_polepositionii>(r);}
}
