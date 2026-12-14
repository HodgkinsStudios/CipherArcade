#include "../arcade.hpp"
#include "../runtime_rom.hpp"
#include "qix/core/Emulator.h"
#include "qix/core/Timing.h"
#include <stdexcept>
#include <filesystem>
namespace arcade {
struct Adapter_qix final : Machine {
 RomSet data; board_qix::Emulator e; board_qix::u64 cursor=0;
 explicit Adapter_qix(const RomSet& r):data(r){ runtime::Scope scope(data);std::string error;if(!e.loadEmbeddedRomSet(error))throw std::runtime_error(error); }
 bool persistent()const override{return true;}
 void loadPersistent(const std::string& path)override{if(!std::filesystem::exists(path))return;std::string error;if(!e.loadNvramFile(path,error))throw std::runtime_error("Cannot load persistent data: "+error);}
 void savePersistent(const std::string& path)override{std::string error;auto tmp=path+".tmp";if(!e.saveNvramFile(tmp,error))throw std::runtime_error("Cannot save persistent data: "+error);std::filesystem::rename(tmp,path);}
 void reset() override {e.reset();cursor=0;audio();}
 void frame() override {e.runFrame();}
 void input(const Players& p) override {auto& s=e.input().state();s.p1_up=p[0].up;s.p1_down=p[0].down;s.p1_left=p[0].left;s.p1_right=p[0].right;s.p1_button1=p[0].fire;s.p1_button2=p[0].fire2;s.p1_coin=p[0].coin;s.p1_start=p[0].start;s.p2_up=p[1].up;s.p2_down=p[1].down;s.p2_left=p[1].left;s.p2_right=p[1].right;s.p2_button1=p[1].fire;s.p2_button2=p[1].fire2;s.p2_coin=p[1].coin;s.p2_start=p[1].start;s.test_advance=p[0].service&1;s.test_next_line=p[0].service&2;s.coin3=p[0].service&4;s.tilt=p[0].service&8;s.test_slew_up=p[0].service&16;s.test_slew_down=p[0].service&32;}
 const std::vector<uint32_t>& pixels() const override {return e.video().framebuffer();}
 int width() const override {return board_qix::QixVideo::NativeWidth;}
 int height() const override {return board_qix::QixVideo::NativeHeight;}
 double hz() const override {return board_qix::QixTiming::frameRateHz();}
 int audioRate() const override {return 192000;}
 std::vector<int16_t> audio() override {std::vector<int16_t> a;board_qix::u64 n=0;e.audio().copySamplesSince(cursor,a,n);cursor=n;return a;}
};
std::unique_ptr<Machine> make_qix(const RomSet& r){return std::make_unique<Adapter_qix>(r);}
}
