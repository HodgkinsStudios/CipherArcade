#include "../arcade.hpp"
#include "../runtime_rom.hpp"
#include "professorpacman/core/Emulator.h"
#include "professorpacman/core/Timing.h"
#include <stdexcept>
namespace arcade {
struct Adapter_professorpacman final : Machine {
 RomSet data; board_professorpacman::Emulator e; board_professorpacman::u64 cursor=0;
 explicit Adapter_professorpacman(const RomSet& r):data(r){ runtime::Scope scope(data);std::string error;if(!e.loadEmbeddedRomSet(error))throw std::runtime_error(error); }
 void reset() override {e.reset();cursor=0;audio();}
 void frame() override {e.runFrame();}
 void input(const Players& p) override {auto& s=e.input().state();s.p1_a=p[0].fire;s.p1_b=p[0].fire2;s.p1_c=p[0].fire3;s.coin1=p[0].coin;s.start1=p[0].start;s.p2_a=p[1].fire;s.p2_b=p[1].fire2;s.p2_c=p[1].fire3;s.coin2=p[1].coin;s.start2=p[1].start;}
 const std::vector<uint32_t>& pixels() const override {return e.video().framebuffer();}
 int width() const override {return board_professorpacman::ProfessorPacVideo::NativeWidth;}
 int height() const override {return board_professorpacman::ProfessorPacVideo::NativeHeight;}
 double hz() const override {return board_professorpacman::ProfessorPacTiming::frameRateHz();}
 int audioChannels()const override{return 2;}
 int audioRate() const override {return 192000;}
 std::vector<int16_t> audio() override {std::vector<int16_t> a;board_professorpacman::u64 n=0;e.audio().copySamplesSince(cursor,a,n);cursor=n;return a;}
};
std::unique_ptr<Machine> make_professorpacman(const RomSet& r){return std::make_unique<Adapter_professorpacman>(r);}
}
