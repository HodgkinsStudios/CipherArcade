#include <cipherarcade/core.h>
#include <cipherarcade/metadata.hpp>
#include "arcade.hpp"
#include <algorithm>
#include <cstdio>
#include <exception>
#include <stdexcept>
#include <utility>
struct ca_machine {
    std::unique_ptr<arcade::Machine> machine;
    std::string id;
    std::vector<int16_t> pcm;
    char error[512]{};
};
namespace {
ca_result fail(ca_machine* h, ca_result r, const char* message) noexcept {
    if(h) std::snprintf(h->error,sizeof h->error,"%s",message);
    return r;
}
template<class F> ca_result call(ca_machine* h, bool loaded, F f) noexcept {
    if(!h) return CA_INVALID_ARGUMENT;
    h->error[0]=0;
    if(loaded&&!h->machine) return fail(h,CA_NOT_LOADED,"No game loaded");
    try { f(); return CA_OK; }
    catch(const std::exception& e) { return fail(h,CA_ERROR,e.what()); }
    catch(...) { return fail(h,CA_ERROR,"Unknown core error"); }
}
}
extern "C" {
uint32_t ca_abi_version(void){return CA_ABI_VERSION;}
const char* ca_core_version(void){return CIPHERARCADE_CORE_VERSION;}
size_t ca_game_count(void){return arcade::games.size();}
const char* ca_game_id(size_t i){return i<arcade::games.size()?arcade::games[i].id.c_str():nullptr;}
const char* ca_game_name(size_t i){return i<arcade::games.size()?arcade::games[i].name.c_str():nullptr;}
const char* ca_action_name(const char* id,unsigned a){try{if(!id||a>8)return nullptr;auto found=std::find_if(arcade::games.begin(),arcade::games.end(),[&](const arcade::Game& g){return g.id==id;});if(found==arcade::games.end())return nullptr;thread_local std::string label;label=arcade::actionName(id,int(a));return label.c_str();}catch(...){return nullptr;}}
ca_machine* ca_create(void){try{return new ca_machine;}catch(...){return nullptr;}}
void ca_destroy(ca_machine* h){delete h;}
const char* ca_last_error(const ca_machine* h){return h?h->error:"Invalid machine handle";}
ca_result ca_load(ca_machine* h,const char* path,const char* expected){if(!path||!*path)return fail(h,CA_INVALID_ARGUMENT,"Empty ROM path");return call(h,false,[&]{auto match=arcade::verify(path);if(expected&&match.id!=expected)throw std::runtime_error("ROM does not match requested game");auto next=arcade::create(match);h->machine=std::move(next);h->id.swap(match.id);h->pcm.clear();});}
ca_result ca_identify(ca_machine* h,const char* path,const char** id){if(!id)return fail(h,CA_INVALID_ARGUMENT,"Missing output pointer");*id=nullptr;if(!path||!*path)return fail(h,CA_INVALID_ARGUMENT,"Empty ROM path");return call(h,false,[&]{auto match=arcade::verify(path);for(const auto& g:arcade::games)if(g.id==match.id){*id=g.id.c_str();return;}throw std::runtime_error("Unknown game ID");});}
void ca_unload(ca_machine* h){if(h){h->machine.reset();h->id.clear();h->pcm.clear();h->error[0]=0;}}
const char* ca_loaded_game_id(const ca_machine* h){return h&&h->machine?h->id.c_str():nullptr;}
ca_result ca_reset(ca_machine* h){return call(h,true,[&]{h->machine->reset();h->machine->input({});h->pcm.clear();});}
ca_result ca_set_input(ca_machine* h,const ca_controls p[2]){return call(h,true,[&]{arcade::Players players{};if(p)for(unsigned i=0;i<2;i++){auto& d=players[i];auto& s=p[i];auto b=[&](unsigned a){return (s.buttons&(1u<<a))!=0;};d.up=b(CA_UP);d.down=b(CA_DOWN);d.left=b(CA_LEFT);d.right=b(CA_RIGHT);d.fire=b(CA_FIRE);d.coin=b(CA_COIN);d.start=b(CA_START);d.fire2=b(CA_FIRE2);d.fire3=b(CA_FIRE3);d.steeringValid=s.steering_valid!=0;d.acceleratorValid=s.accelerator_valid!=0;d.brakeValid=s.brake_valid!=0;auto axis=[](int32_t v){return std::clamp(v,int32_t(-32767),int32_t(32767));};d.steering=axis(s.steering);d.accelerator=axis(s.accelerator);d.brake=axis(s.brake);d.mouseX=axis(s.mouse_x);d.mouseY=axis(s.mouse_y);d.service=s.service;}h->machine->input(players);});}
ca_result ca_step(ca_machine* h){return call(h,true,[&]{h->machine->frame();h->pcm=h->machine->audio();});}
ca_result ca_get_video(const ca_machine* h,ca_video* out){if(!h||!out)return CA_INVALID_ARGUMENT;*out={};if(!h->machine)return CA_NOT_LOADED;try{auto& m=*h->machine;auto& p=m.pixels();auto aspect=arcade::displayAspect(h->id,m.width(),m.height());*out={p.data(),p.size(),m.pixelWidth(),m.pixelHeight(),aspect.first,aspect.second,m.hz()};return CA_OK;}catch(...){return CA_ERROR;}}
ca_result ca_get_audio(const ca_machine* h,ca_audio* out){if(!h||!out)return CA_INVALID_ARGUMENT;*out={};if(!h->machine)return CA_NOT_LOADED;try{*out={h->pcm.data(),h->pcm.size(),h->machine->audioRate(),h->machine->audioChannels()};return CA_OK;}catch(...){return CA_ERROR;}}
int ca_has_persistence(const ca_machine* h){try{return h&&h->machine&&h->machine->persistent();}catch(...){return 0;}}
ca_result ca_load_persistent(ca_machine* h,const char* path){if(!path||!*path)return fail(h,CA_INVALID_ARGUMENT,"Empty persistence path");return call(h,true,[&]{if(!h->machine->persistent())throw std::runtime_error("Persistence not supported");h->machine->loadPersistent(path);});}
ca_result ca_save_persistent(ca_machine* h,const char* path){if(!path||!*path)return fail(h,CA_INVALID_ARGUMENT,"Empty persistence path");return call(h,true,[&]{if(!h->machine->persistent())throw std::runtime_error("Persistence not supported");h->machine->savePersistent(path);});}
}
