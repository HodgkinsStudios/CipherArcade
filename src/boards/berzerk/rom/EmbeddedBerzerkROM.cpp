#include "../../../runtime_rom.hpp"
#include <algorithm>
#include <iterator>
#define r1c_start (::arcade::runtime::begin("rom/1c-0"))
#define r1c_begin (::arcade::runtime::begin("rom/1c-0"))
#define r1c_end (::arcade::runtime::end("rom/1c-0"))
#define r1d_start (::arcade::runtime::begin("rom/1d-1"))
#define r1d_begin (::arcade::runtime::begin("rom/1d-1"))
#define r1d_end (::arcade::runtime::end("rom/1d-1"))
#define r3d_start (::arcade::runtime::begin("rom/3d-2"))
#define r3d_begin (::arcade::runtime::begin("rom/3d-2"))
#define r3d_end (::arcade::runtime::end("rom/3d-2"))
#define r5d_start (::arcade::runtime::begin("rom/5d-3"))
#define r5d_begin (::arcade::runtime::begin("rom/5d-3"))
#define r5d_end (::arcade::runtime::end("rom/5d-3"))
#define r6d_start (::arcade::runtime::begin("rom/6d-4"))
#define r6d_begin (::arcade::runtime::begin("rom/6d-4"))
#define r6d_end (::arcade::runtime::end("rom/6d-4"))
#define r5c_start (::arcade::runtime::begin("rom/5c-5"))
#define r5c_begin (::arcade::runtime::begin("rom/5c-5"))
#define r5c_end (::arcade::runtime::end("rom/5c-5"))
#define v1c_start (::arcade::runtime::begin("rom/berzerk_r_vo_1c.1c"))
#define v1c_begin (::arcade::runtime::begin("rom/berzerk_r_vo_1c.1c"))
#define v1c_end (::arcade::runtime::end("rom/berzerk_r_vo_1c.1c"))
#define v2c_start (::arcade::runtime::begin("rom/berzerk_r_vo_2c.2c"))
#define v2c_begin (::arcade::runtime::begin("rom/berzerk_r_vo_2c.2c"))
#define v2c_end (::arcade::runtime::end("rom/berzerk_r_vo_2c.2c"))
#include "EmbeddedBerzerkROM.h"
#include <algorithm>
#include <cstddef>
namespace board_berzerk { namespace {

     
 
bool put(std::vector<u8>& dst,std::size_t off,const unsigned char* b,const unsigned char* e,std::size_t expected,const char* n,std::string& err){std::size_t sz=(std::size_t)(e-b);if(sz!=expected){err=std::string("Embedded ROM has wrong size: ")+n;return false;}std::copy(b,e,dst.begin()+off);return true;}
}
bool loadEmbeddedBerzerkROM(BerzerkROMImage& im,std::string& err){
    im.program.assign(0x4000,0xff);im.speech.assign(0x1000,0xff);
    if(!put(im.program,0x0000,r1c_begin,r1c_end,0x800,"1c-0",err) || !put(im.program,0x1000,r1d_begin,r1d_end,0x800,"1d-1",err) || !put(im.program,0x1800,r3d_begin,r3d_end,0x800,"3d-2",err) || !put(im.program,0x2000,r5d_begin,r5d_end,0x800,"5d-3",err) || !put(im.program,0x2800,r6d_begin,r6d_end,0x800,"6d-4",err) || !put(im.program,0x3000,r5c_begin,r5c_end,0x800,"5c-5",err) || !put(im.speech,0,v1c_begin,v1c_end,0x800,"voice 1c",err) || !put(im.speech,0x800,v2c_begin,v2c_end,0x800,"voice 2c",err))return false;
    err.clear();return true;
}
} // namespace board_berzerk
