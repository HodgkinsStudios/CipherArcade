#include "../arcade.hpp"
#include "../runtime_rom.hpp"
#include "rainbowislands/core/Emulator.h"
#include "rainbowislands/core/Timing.h"
#include <stdexcept>
namespace arcade {
struct Adapter_rainbowislands final : Machine {
 RomSet data; board_rainbowislands::Emulator e; board_rainbowislands::u64 cursor=0;
 explicit Adapter_rainbowislands(const RomSet& r):data(r){ runtime::Scope scope(data);std::string error;if(!e.loadEmbeddedRomSet(error))throw std::runtime_error(error); }
 void reset() override {e.reset();cursor=0;audio();}
 void frame() override {e.runFrame();}
 void input(const Players& p) override {auto& s=e.input().state();s.p1_up=p[0].up;s.p1_down=p[0].down;s.p1_left=p[0].left;s.p1_right=p[0].right;s.p1_button1=p[0].fire;s.p1_button2=p[0].fire2;s.coin1=p[0].coin;s.start1=p[0].start;s.p2_up=p[1].up;s.p2_down=p[1].down;s.p2_left=p[1].left;s.p2_right=p[1].right;s.p2_button1=p[1].fire;s.p2_button2=p[1].fire2;s.coin2=p[1].coin;s.start2=p[1].start;}
 const std::vector<uint32_t>& pixels() const override {return e.video().framebuffer();}
 int width() const override {return board_rainbowislands::RainbowVideo::NativeWidth;}
 int height() const override {return board_rainbowislands::RainbowVideo::NativeHeight;}
 double hz() const override {return board_rainbowislands::RainbowTiming::frameRateHz();}
 int audioRate() const override {return 62500;}
 std::vector<int16_t> audio() override {std::vector<int16_t> a;board_rainbowislands::u64 n=0;e.audio().copySamplesSince(cursor,a,n);cursor=n;return a;}
};
std::unique_ptr<Machine> make_rainbowislands(const RomSet& r){return std::make_unique<Adapter_rainbowislands>(r);}
}
