#include "../arcade.hpp"
#include "../runtime_rom.hpp"
#include "jungler/core/JunglerMachine.h"
#include <stdexcept>
namespace arcade {struct Adapter_jungler final:Machine{RomSet data;JunglerMachine e;
explicit Adapter_jungler(const RomSet& r):data(r){runtime::Scope scope(data);if(!e.initialize())throw std::runtime_error("Jungler initialization failed");}
void reset()override{e.reset();e.clearAudio();}void frame()override{e.runFrame();}
void input(const Players& p)override{JunglerInputs i{};i.up=p[0].up;i.down=p[0].down;i.left=p[0].left;i.right=p[0].right;i.button=p[0].fire;i.p2_up=p[1].up;i.p2_down=p[1].down;i.p2_left=p[1].left;i.p2_right=p[1].right;i.p2_button=p[1].fire;i.coin1=p[0].coin;i.coin2=p[1].coin;i.start1=p[0].start;i.start2=p[1].start;e.setInputs(i);}
const std::vector<uint32_t>& pixels()const override{return e.framebuffer();}int width()const override{return JunglerVideo::WIDTH;}int height()const override{return JunglerVideo::HEIGHT;}double hz()const override{return JunglerMachine::FRAME_RATE;}int audioRate()const override{return 48000;}std::vector<int16_t> audio()override{auto a=e.audioBuffer();e.clearAudio();return a;}};
std::unique_ptr<Machine> make_jungler(const RomSet& r){return std::make_unique<Adapter_jungler>(r);}}
