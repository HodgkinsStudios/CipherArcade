#include "../arcade.hpp"
#include "../runtime_rom.hpp"
#include "poleposition/core/Emulator.h"
#include "poleposition/core/Timing.h"
#include <stdexcept>
#include <algorithm>
#include <filesystem>
#include <fstream>
namespace arcade {
struct Adapter_poleposition final : Machine {
 RomSet data; board_poleposition::Emulator e; board_poleposition::u64 cursor=0;
 explicit Adapter_poleposition(const RomSet& r):data(r){ runtime::Scope scope(data);std::string error;if(!e.loadEmbeddedRomSet(error))throw std::runtime_error(error); }
 bool persistent()const override{return true;}
 void loadPersistent(const std::string& path)override{if(!std::filesystem::exists(path))return;auto& nv=e.bus().nvram();std::ifstream f(path,std::ios::binary);f.read(reinterpret_cast<char*>(nv.data()),nv.size());if(!f||f.peek()!=EOF)throw std::runtime_error("Invalid racing NVRAM");}
 void savePersistent(const std::string& path)override{auto& nv=e.bus().nvram();auto tmp=path+".tmp";std::ofstream f(tmp,std::ios::binary);f.write(reinterpret_cast<const char*>(nv.data()),nv.size());f.close();if(!f)throw std::runtime_error("Cannot save racing NVRAM");std::filesystem::rename(tmp,path);}
 void reset() override {e.reset();cursor=0;audio();}
 void frame() override {e.runFrame();}
 void input(const Players& p) override {auto& s=e.input().state();s.p1_up=p[0].up;s.p1_down=p[0].down;s.p1_left=p[0].left;s.p1_right=p[0].right;s.coin1=p[0].coin;s.start1=p[0].start;s.p2_up=p[1].up;s.p2_down=p[1].down;s.p2_left=p[1].left;s.p2_right=p[1].right;s.coin2=p[1].coin;s.start2=p[1].start;auto pedal=[](int v){return static_cast<uint8_t>(std::clamp((v+32767)*144/65534,0,144));};e.input().setAnalogDriving(p[0].steeringValid,static_cast<uint8_t>((p[0].steering*127)/32767),p[0].acceleratorValid,pedal(p[0].accelerator),p[0].brakeValid,pedal(p[0].brake));}
 const std::vector<uint32_t>& pixels() const override {return e.video().framebuffer();}
 int width() const override {return board_poleposition::PolePositionVideo::NativeWidth;}
 int height() const override {return board_poleposition::PolePositionVideo::NativeHeight;}
 double hz() const override {return board_poleposition::PolePositionTiming::frameRateHz();}
 int audioChannels()const override{return 2;}
 int audioRate() const override {return 192000;}
 std::vector<int16_t> audio() override {std::vector<int16_t> a;board_poleposition::u64 n=0;e.audio().copySamplesSince(cursor,a,n);cursor=n;return a;}
};
std::unique_ptr<Machine> make_poleposition(const RomSet& r){return std::make_unique<Adapter_poleposition>(r);}
}
