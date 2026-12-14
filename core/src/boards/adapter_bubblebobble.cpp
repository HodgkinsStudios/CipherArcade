#include "../arcade.hpp"
#include "../runtime_rom.hpp"
#include "bubblebobble/core/Emulator.h"
#include "bubblebobble/core/Timing.h"
#include <stdexcept>
namespace arcade {
struct Adapter_bubblebobble final : Machine {
 RomSet data; board_bubblebobble::Emulator e; board_bubblebobble::u64 cursor=0;
 explicit Adapter_bubblebobble(const RomSet& r):data(r){ runtime::Scope scope(data);std::string error;if(!e.loadEmbeddedRomSet(error))throw std::runtime_error(error); }
 void reset() override {e.reset();cursor=0;audio();}
 void frame() override {e.runFrame();}
 void input(const Players& p) override {auto& s=e.input().state();s.p1_up=p[0].fire2;s.p1_down=p[0].fire;s.p1_left=p[0].left;s.p1_right=p[0].right;s.coin1=p[0].coin;s.start1=p[0].start;s.p2_up=p[1].fire2;s.p2_down=p[1].fire;s.p2_left=p[1].left;s.p2_right=p[1].right;s.coin2=p[1].coin;s.start2=p[1].start;}
 const std::vector<uint32_t>& pixels() const override {return e.video().framebuffer();}
 int width() const override {return board_bubblebobble::BubbleVideo::NativeWidth;}
 int height() const override {return board_bubblebobble::BubbleVideo::NativeHeight;}
 double hz() const override {return board_bubblebobble::BubbleTiming::frameRateHz();}
 int audioRate() const override {return 48000;}
 std::vector<int16_t> audio() override {std::vector<int16_t> a;board_bubblebobble::u64 n=0;e.audio().copySamplesSince(cursor,a,n);cursor=n;return a;}
};
std::unique_ptr<Machine> make_bubblebobble(const RomSet& r){return std::make_unique<Adapter_bubblebobble>(r);}
}
