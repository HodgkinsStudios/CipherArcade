#include "../arcade.hpp"
#include "../runtime_rom.hpp"
#include "tetris/core/Emulator.h"
#include "tetris/core/Timing.h"
#include <stdexcept>
#include <filesystem>
#include <fstream>
namespace arcade {
struct Adapter_tetris final : Machine {
 RomSet data; board_tetris::Emulator e; board_tetris::u64 cursor=0;
 explicit Adapter_tetris(const RomSet& r):data(r){ runtime::Scope scope(data);std::string error;if(!e.loadEmbeddedRomSet(error))throw std::runtime_error(error); }
 bool persistent()const override{return true;}
 void loadPersistent(const std::string& path)override{if(!std::filesystem::exists(path))return;auto nv=e.bus().eeprom();std::ifstream f(path,std::ios::binary);f.read(reinterpret_cast<char*>(nv.data()),nv.size());if(!f||f.peek()!=EOF)throw std::runtime_error("Invalid Tetris EEPROM");e.bus().setEEPROMData(nv);}
 void savePersistent(const std::string& path)override{auto& nv=e.bus().eeprom();auto tmp=path+".tmp";std::ofstream f(tmp,std::ios::binary);f.write(reinterpret_cast<const char*>(nv.data()),nv.size());f.close();if(!f)throw std::runtime_error("Cannot save Tetris EEPROM");std::filesystem::rename(tmp,path);}
 void reset() override {e.reset();cursor=0;audio();}
 void frame() override {e.runFrame();}
 void input(const Players& p) override {auto& s=e.input().state();s.p1_up=p[0].up||p[0].fire;s.p1_down=p[0].down;s.p1_left=p[0].left;s.p1_right=p[0].right;s.coin1=p[0].coin;s.start1=p[0].start;s.p2_up=p[1].up||p[1].fire;s.p2_down=p[1].down;s.p2_left=p[1].left;s.p2_right=p[1].right;s.coin2=p[1].coin;s.start2=p[1].start;}
 const std::vector<uint32_t>& pixels() const override {return e.video().framebuffer();}
 int width() const override {return board_tetris::TetrisVideo::NativeWidth;}
 int height() const override {return board_tetris::TetrisVideo::NativeHeight;}
 double hz() const override {return board_tetris::TetrisTiming::frameRateHz();}
 int audioRate() const override {return 192000;}
 std::vector<int16_t> audio() override {std::vector<int16_t> a;board_tetris::u64 n=0;e.audio().copySamplesSince(cursor,a,n);cursor=n;return a;}
};
std::unique_ptr<Machine> make_tetris(const RomSet& r){return std::make_unique<Adapter_tetris>(r);}
}
