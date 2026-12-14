#include "arcade.hpp"
#include "boards/pacman/core/Emulator.h"
#include "boards/pacman/core/Timing.h"
#include "boards/pacmanplus/core/Emulator.h"
#include "boards/pacmanplus/core/Timing.h"
#include "boards/spaceinvaders/core/Emulator.h"
#include "boards/spaceinvaders/core/Timing.h"
#include <stdexcept>
#include <algorithm>
namespace arcade {
template<class E,class R,class T> struct Pac : Machine {E e;uint64_t cursor=0;explicit Pac(const RomSet& rs){std::vector<R> files;for(auto& [n,b]:rs)files.push_back({n.c_str(),b.data(),b.size()});std::string err;if(!e.loadVerifiedMemory(files,err))throw std::runtime_error(err);}void reset()override{e.reset();e.input().releaseMomentaryInputs();cursor=e.audio().samplesGenerated();}void frame()override{e.runFrame();}void input(const Players& p)override{auto& s=e.input().state();s.p1_up=p[0].up;s.p1_down=p[0].down;s.p1_left=p[0].left;s.p1_right=p[0].right;s.p2_up=p[1].up;s.p2_down=p[1].down;s.p2_left=p[1].left;s.p2_right=p[1].right;s.coin1=p[0].coin;s.coin2=p[1].coin;s.start1=p[0].start;s.start2=p[1].start;}const std::vector<uint32_t>& pixels()const override{return e.video().framebuffer();}int width()const override{return 224;}int height()const override{return 288;}double hz()const override{return T::frameRateHz();}std::vector<int16_t> audio()override{std::vector<int16_t> a;decltype(e.audio().samplesGenerated()) next=0;e.audio().copySamplesSince(cursor,a,next);cursor=next;return a;}};
struct Inv:Machine{invemu::Emulator e;uint64_t cursor=0;explicit Inv(const RomSet& rs){std::array<invemu::u8,0x6000> b{};int pos=0;for(char c:std::string("hgfe")){auto& x=rs.at(std::string("invaders.")+c);std::copy(x.begin(),x.end(),b.begin()+pos);pos+=x.size();}std::string err;if(!e.loadVerifiedMemory(b,err))throw std::runtime_error(err);}void reset()override{e.reset();e.input().releaseMomentaryInputs();cursor=e.audio().samplesGenerated();}void frame()override{e.runFrame();}void input(const Players& p)override{auto& s=e.input().state();s.p1_left=p[0].left;s.p1_right=p[0].right;s.p1_fire=p[0].fire;s.p2_left=p[1].left;s.p2_right=p[1].right;s.p2_fire=p[1].fire;s.coin1=p[0].coin||p[1].coin;s.start1=p[0].start;s.start2=p[1].start;}const std::vector<uint32_t>& pixels()const override{return e.video().framebuffer();}int width()const override{return 224;}int height()const override{return 260;}double hz()const override{return invemu::SpaceInvadersTiming::frameRateHz();}std::vector<int16_t> audio()override{std::vector<int16_t> a;invemu::u64 next;e.audio().copySamplesSince(cursor,a,next);cursor=next;return a;}};
std::unique_ptr<Machine> make_berzerk(const RomSet&);
std::unique_ptr<Machine> make_bubblebobble(const RomSet&);
std::unique_ptr<Machine> make_centipede(const RomSet&);
std::unique_ptr<Machine> make_digdug(const RomSet&);
std::unique_ptr<Machine> make_dokidokipenguinland(const RomSet&);
std::unique_ptr<Machine> make_flicky(const RomSet&);
std::unique_ptr<Machine> make_galaga(const RomSet&);
std::unique_ptr<Machine> make_galaxian(const RomSet&);
std::unique_ptr<Machine> make_jrpacman(const RomSet&);
std::unique_ptr<Machine> make_kungfumaster(const RomSet&);
std::unique_ptr<Machine> make_mappy(const RomSet&);
std::unique_ptr<Machine> make_mariobros(const RomSet&);
std::unique_ptr<Machine> make_millipede(const RomSet&);
std::unique_ptr<Machine> make_missilecommand(const RomSet&);
std::unique_ptr<Machine> make_mrdo(const RomSet&);
std::unique_ptr<Machine> make_mspacman(const RomSet&);
std::unique_ptr<Machine> make_naughtymouse(const RomSet&);
std::unique_ptr<Machine> make_pacland(const RomSet&);
std::unique_ptr<Machine> make_pacpal(const RomSet&);
std::unique_ptr<Machine> make_pengo(const RomSet&);
std::unique_ptr<Machine> make_poleposition(const RomSet&);
std::unique_ptr<Machine> make_polepositionii(const RomSet&);
std::unique_ptr<Machine> make_professorpacman(const RomSet&);
std::unique_ptr<Machine> make_saintdragon(const RomSet&);
std::unique_ptr<Machine> make_scramble(const RomSet&);
std::unique_ptr<Machine> make_spectar(const RomSet&);
std::unique_ptr<Machine> make_superpacman(const RomSet&);
std::unique_ptr<Machine> make_tapper(const RomSet&);
std::unique_ptr<Machine> make_burgertime(const RomSet&);
std::unique_ptr<Machine> make_digdugii(const RomSet&);
std::unique_ptr<Machine> make_donkeykong3(const RomSet&);
std::unique_ptr<Machine> make_donkeykong(const RomSet&);
std::unique_ptr<Machine> make_elevatoraction(const RomSet&);
std::unique_ptr<Machine> make_frogger(const RomSet&);
std::unique_ptr<Machine> make_kingballoon(const RomSet&);
std::unique_ptr<Machine> make_pacmania(const RomSet&);
std::unique_ptr<Machine> make_qbert(const RomSet&);
std::unique_ptr<Machine> make_qix(const RomSet&);
std::unique_ptr<Machine> make_rainbowislands(const RomSet&);
std::unique_ptr<Machine> make_tetris(const RomSet&);
std::unique_ptr<Machine> make_xevious(const RomSet&);
std::unique_ptr<Machine> make_jungler(const RomSet&);
std::unique_ptr<Machine> create(const Match& m){if(m.id=="pacman")return std::make_unique<Pac<pacman_core::Emulator,pacman_core::RomMemoryFile,pacman_core::PacmanTiming>>(m.roms);if(m.id=="pacmanplus")return std::make_unique<Pac<pacplus_core::Emulator,pacplus_core::RomMemoryFile,pacplus_core::PacmanTiming>>(m.roms);if(m.id=="spaceinvaders")return std::make_unique<Inv>(m.roms);if(m.id=="berzerk")return make_berzerk(m.roms);if(m.id=="bubblebobble")return make_bubblebobble(m.roms);if(m.id=="centipede")return make_centipede(m.roms);if(m.id=="digdug")return make_digdug(m.roms);if(m.id=="dokidokipenguinland")return make_dokidokipenguinland(m.roms);if(m.id=="flicky")return make_flicky(m.roms);if(m.id=="galaga")return make_galaga(m.roms);if(m.id=="galaxian")return make_galaxian(m.roms);if(m.id=="jrpacman")return make_jrpacman(m.roms);if(m.id=="kungfumaster")return make_kungfumaster(m.roms);if(m.id=="mappy")return make_mappy(m.roms);if(m.id=="mariobros")return make_mariobros(m.roms);if(m.id=="millipede")return make_millipede(m.roms);if(m.id=="missilecommand")return make_missilecommand(m.roms);if(m.id=="mrdo")return make_mrdo(m.roms);if(m.id=="mspacman")return make_mspacman(m.roms);if(m.id=="naughtymouse")return make_naughtymouse(m.roms);if(m.id=="pacland")return make_pacland(m.roms);if(m.id=="pacpal")return make_pacpal(m.roms);if(m.id=="pengo")return make_pengo(m.roms);if(m.id=="poleposition")return make_poleposition(m.roms);if(m.id=="polepositionii")return make_polepositionii(m.roms);if(m.id=="professorpacman")return make_professorpacman(m.roms);if(m.id=="saintdragon")return make_saintdragon(m.roms);if(m.id=="scramble")return make_scramble(m.roms);if(m.id=="spectar")return make_spectar(m.roms);if(m.id=="superpacman")return make_superpacman(m.roms);if(m.id=="tapper")return make_tapper(m.roms);if(m.id=="burgertime")return make_burgertime(m.roms);if(m.id=="digdugii")return make_digdugii(m.roms);if(m.id=="donkeykong3")return make_donkeykong3(m.roms);if(m.id=="donkeykong")return make_donkeykong(m.roms);if(m.id=="elevatoraction")return make_elevatoraction(m.roms);if(m.id=="frogger")return make_frogger(m.roms);if(m.id=="kingballoon")return make_kingballoon(m.roms);if(m.id=="pacmania")return make_pacmania(m.roms);if(m.id=="qbert")return make_qbert(m.roms);if(m.id=="qix")return make_qix(m.roms);if(m.id=="rainbowislands")return make_rainbowislands(m.roms);if(m.id=="tetris")return make_tetris(m.roms);if(m.id=="xevious")return make_xevious(m.roms);if(m.id=="jungler")return make_jungler(m.roms);throw std::runtime_error("Machine not integrated");}
}
