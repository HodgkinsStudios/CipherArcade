#include "../arcade.hpp"
#include "../runtime_rom.hpp"
#include "tapper/core/Emulator.h"
#include "tapper/core/Timing.h"
#include <stdexcept>
#include <filesystem>
#include <fstream>
namespace arcade {
struct Adapter_tapper final : Machine {
 RomSet data; board_tapper::Emulator e; board_tapper::u64 cursor=0;
 explicit Adapter_tapper(const RomSet& r):data(r){ runtime::Scope scope(data);std::string error;if(!e.loadEmbeddedRomSet(error))throw std::runtime_error(error); }
 bool persistent()const override{return true;}
 void loadPersistent(const std::string& path)override{if(!std::filesystem::exists(path))return;std::ifstream f(path,std::ios::binary);std::vector<uint8_t> v((std::istreambuf_iterator<char>(f)),{});if(!f.is_open()||f.bad()||!e.loadNvram(v))throw std::runtime_error("Cannot load Tapper NVRAM");}
 void savePersistent(const std::string& path)override{std::vector<uint8_t> v;e.copyNvram(v);auto tmp=path+".tmp";std::ofstream f(tmp,std::ios::binary);f.write(reinterpret_cast<const char*>(v.data()),v.size());f.close();if(!f)throw std::runtime_error("Cannot save Tapper NVRAM");std::filesystem::rename(tmp,path);}
 void reset() override {e.reset();cursor=0;audio();}
 void frame() override {e.runFrame();}
 void input(const Players& p) override {auto& s=e.input().state();s.p1_up=p[0].up;s.p1_down=p[0].down;s.p1_left=p[0].left;s.p1_right=p[0].right;s.p1_button1=p[0].fire;s.coin1=p[0].coin;s.start1=p[0].start;s.p2_up=p[1].up;s.p2_down=p[1].down;s.p2_left=p[1].left;s.p2_right=p[1].right;s.p2_button1=p[1].fire;s.coin2=p[1].coin;s.start2=p[1].start;}
 const std::vector<uint32_t>& pixels() const override {return e.video().framebuffer();}
 int width() const override {return board_tapper::McrVideo::NativeWidth;}
 int height() const override {return board_tapper::McrVideo::NativeHeight;}
 double hz() const override {return board_tapper::McrTiming::frameRateHz();}
 int audioChannels()const override{return 2;}
 int audioRate() const override {return 192000;}
 std::vector<int16_t> audio() override {std::vector<int16_t> a;board_tapper::u64 n=0;e.audio().copyStereoSamplesSince(cursor,a,n);cursor=n;return a;}
};
std::unique_ptr<Machine> make_tapper(const RomSet& r){return std::make_unique<Adapter_tapper>(r);}
}
