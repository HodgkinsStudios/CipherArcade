#include "../arcade.hpp"
#include "../runtime_rom.hpp"
#include "galaxian/core/Emulator.h"
#include "galaxian/core/Timing.h"
#include <stdexcept>
namespace arcade {
struct Adapter_galaxian final : Machine {
 RomSet data; board_galaxian::Emulator e; board_galaxian::u64 cursor=0;
 explicit Adapter_galaxian(const RomSet& r):data(r){ runtime::Scope scope(data);std::string error;if(!e.loadEmbeddedRomSet(error))throw std::runtime_error(error); }
 void reset() override {e.reset();cursor=0;audio();}
 void frame() override {e.runFrame();}
 void input(const Players& p) override {auto& s=e.input().state();s.p1_left=p[0].left;s.p1_right=p[0].right;s.p1_fire=p[0].fire;s.coin1=p[0].coin;s.start1=p[0].start;s.p2_left=p[1].left;s.p2_right=p[1].right;s.p2_fire=p[1].fire;s.coin2=p[1].coin;s.start2=p[1].start;}
 const std::vector<uint32_t>& pixels() const override {return e.video().framebuffer();}
 int width() const override {return board_galaxian::GalaxianVideo::NativeWidth;}
 int height() const override {return board_galaxian::GalaxianVideo::NativeHeight;}
 double hz() const override {return board_galaxian::GalaxianTiming::frameRateHz();}
 int pixelWidth()const override{return board_galaxian::GalaxianVideo::FramebufferWidth;}
 int pixelHeight()const override{return board_galaxian::GalaxianVideo::FramebufferHeight;}
 int audioRate() const override {return 192000;}
 std::vector<int16_t> audio() override {std::vector<int16_t> a;board_galaxian::u64 n=0;e.audio().copySamplesSince(cursor,a,n);cursor=n;return a;}
};
std::unique_ptr<Machine> make_galaxian(const RomSet& r){return std::make_unique<Adapter_galaxian>(r);}
}
