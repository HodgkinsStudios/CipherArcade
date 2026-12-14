#include "../arcade.hpp"
#include "../runtime_rom.hpp"
#include "missilecommand/core/Emulator.h"
#include "missilecommand/core/Timing.h"
#include <stdexcept>
namespace arcade {
struct Adapter_missilecommand final : Machine {
 RomSet data; board_missilecommand::Emulator e; board_missilecommand::u64 cursor=0;
 explicit Adapter_missilecommand(const RomSet& r):data(r){ runtime::Scope scope(data);std::string error;if(!e.loadEmbeddedRomSet(error))throw std::runtime_error(error); }
 void reset() override {e.reset();cursor=0;audio();}
 void frame() override {e.runFrame();}
 void input(const Players& p) override {auto& s=e.input().state();s.p1_up=p[0].up;s.p1_down=p[0].down;s.p1_left=p[0].left;s.p1_right=p[0].right;s.p1_fire_left=p[0].fire;s.p1_fire_center=p[0].fire2;s.p1_fire_right=p[0].fire3;s.coin1=p[0].coin;s.start1=p[0].start;s.p2_up=p[1].up;s.p2_down=p[1].down;s.p2_left=p[1].left;s.p2_right=p[1].right;s.p2_fire_left=p[1].fire;s.p2_fire_center=p[1].fire2;s.p2_fire_right=p[1].fire3;s.coin2=p[1].coin;s.start2=p[1].start;}
 const std::vector<uint32_t>& pixels() const override {return e.video().framebuffer();}
 int width() const override {return board_missilecommand::MissileVideo::NativeWidth;}
 int height() const override {return board_missilecommand::MissileVideo::NativeHeight;}
 double hz() const override {return board_missilecommand::MissileTiming::frameRateHz();}
 int audioRate() const override {return 192000;}
 std::vector<int16_t> audio() override {std::vector<int16_t> a;board_missilecommand::u64 n=0;e.audio().copySamplesSince(cursor,a,n);cursor=n;return a;}
};
std::unique_ptr<Machine> make_missilecommand(const RomSet& r){return std::make_unique<Adapter_missilecommand>(r);}
}
