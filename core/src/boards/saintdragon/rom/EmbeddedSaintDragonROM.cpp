#include "../../../runtime_rom.hpp"
#include <algorithm>
#include <iterator>
#define r_jsd01_start (::arcade::runtime::begin("rom/jsd-01.bin"))
#define r_jsd01_begin (::arcade::runtime::begin("rom/jsd-01.bin"))
#define r_jsd01_end (::arcade::runtime::end("rom/jsd-01.bin"))
#define r_jsd02_start (::arcade::runtime::begin("rom/jsd-02.bin"))
#define r_jsd02_begin (::arcade::runtime::begin("rom/jsd-02.bin"))
#define r_jsd02_end (::arcade::runtime::end("rom/jsd-02.bin"))
#define r_jsd05_start (::arcade::runtime::begin("rom/jsd-05.bin"))
#define r_jsd05_begin (::arcade::runtime::begin("rom/jsd-05.bin"))
#define r_jsd05_end (::arcade::runtime::end("rom/jsd-05.bin"))
#define r_jsd06_start (::arcade::runtime::begin("rom/jsd-06.bin"))
#define r_jsd06_begin (::arcade::runtime::begin("rom/jsd-06.bin"))
#define r_jsd06_end (::arcade::runtime::end("rom/jsd-06.bin"))
#define r_jsd07_start (::arcade::runtime::begin("rom/jsd-07.bin"))
#define r_jsd07_begin (::arcade::runtime::begin("rom/jsd-07.bin"))
#define r_jsd07_end (::arcade::runtime::end("rom/jsd-07.bin"))
#define r_jsd08_start (::arcade::runtime::begin("rom/jsd-08.bin"))
#define r_jsd08_begin (::arcade::runtime::begin("rom/jsd-08.bin"))
#define r_jsd08_end (::arcade::runtime::end("rom/jsd-08.bin"))
#define r_jsd09_start (::arcade::runtime::begin("rom/jsd-09.bin"))
#define r_jsd09_begin (::arcade::runtime::begin("rom/jsd-09.bin"))
#define r_jsd09_end (::arcade::runtime::end("rom/jsd-09.bin"))
#define r_jsd10_start (::arcade::runtime::begin("rom/jsd-10.bin"))
#define r_jsd10_begin (::arcade::runtime::begin("rom/jsd-10.bin"))
#define r_jsd10_end (::arcade::runtime::end("rom/jsd-10.bin"))
#define r_jsd11_start (::arcade::runtime::begin("rom/jsd-11.bin"))
#define r_jsd11_begin (::arcade::runtime::begin("rom/jsd-11.bin"))
#define r_jsd11_end (::arcade::runtime::end("rom/jsd-11.bin"))
#define r_jsd12_start (::arcade::runtime::begin("rom/jsd-12.bin"))
#define r_jsd12_begin (::arcade::runtime::begin("rom/jsd-12.bin"))
#define r_jsd12_end (::arcade::runtime::end("rom/jsd-12.bin"))
#define r_jsd13_start (::arcade::runtime::begin("rom/jsd-13.bin"))
#define r_jsd13_begin (::arcade::runtime::begin("rom/jsd-13.bin"))
#define r_jsd13_end (::arcade::runtime::end("rom/jsd-13.bin"))
#define r_jsd14_start (::arcade::runtime::begin("rom/jsd-14.bin"))
#define r_jsd14_begin (::arcade::runtime::begin("rom/jsd-14.bin"))
#define r_jsd14_end (::arcade::runtime::end("rom/jsd-14.bin"))
#define r_jsd15_start (::arcade::runtime::begin("rom/jsd-15.bin"))
#define r_jsd15_begin (::arcade::runtime::begin("rom/jsd-15.bin"))
#define r_jsd15_end (::arcade::runtime::end("rom/jsd-15.bin"))
#define r_jsd16_start (::arcade::runtime::begin("rom/jsd-16.bin"))
#define r_jsd16_begin (::arcade::runtime::begin("rom/jsd-16.bin"))
#define r_jsd16_end (::arcade::runtime::end("rom/jsd-16.bin"))
#define r_jsd17_start (::arcade::runtime::begin("rom/jsd-17.bin"))
#define r_jsd17_begin (::arcade::runtime::begin("rom/jsd-17.bin"))
#define r_jsd17_end (::arcade::runtime::end("rom/jsd-17.bin"))
#define r_jsd18_start (::arcade::runtime::begin("rom/jsd-18.bin"))
#define r_jsd18_begin (::arcade::runtime::begin("rom/jsd-18.bin"))
#define r_jsd18_end (::arcade::runtime::end("rom/jsd-18.bin"))
#define r_jsd19_start (::arcade::runtime::begin("rom/jsd-19.bin"))
#define r_jsd19_begin (::arcade::runtime::begin("rom/jsd-19.bin"))
#define r_jsd19_end (::arcade::runtime::end("rom/jsd-19.bin"))
#define r_jsd20_start (::arcade::runtime::begin("rom/jsd-20.bin"))
#define r_jsd20_begin (::arcade::runtime::begin("rom/jsd-20.bin"))
#define r_jsd20_end (::arcade::runtime::end("rom/jsd-20.bin"))
#define r_jsd21_start (::arcade::runtime::begin("rom/jsd-21.bin"))
#define r_jsd21_begin (::arcade::runtime::begin("rom/jsd-21.bin"))
#define r_jsd21_end (::arcade::runtime::end("rom/jsd-21.bin"))
#define r_jsd22_start (::arcade::runtime::begin("rom/jsd-22.bin"))
#define r_jsd22_begin (::arcade::runtime::begin("rom/jsd-22.bin"))
#define r_jsd22_end (::arcade::runtime::end("rom/jsd-22.bin"))
#define r_jsd23_start (::arcade::runtime::begin("rom/jsd-23.bin"))
#define r_jsd23_begin (::arcade::runtime::begin("rom/jsd-23.bin"))
#define r_jsd23_end (::arcade::runtime::end("rom/jsd-23.bin"))
#define r_prom_start (::arcade::runtime::begin("rom/prom.14m"))
#define r_prom_begin (::arcade::runtime::begin("rom/prom.14m"))
#define r_prom_end (::arcade::runtime::end("rom/prom.14m"))
#include "SaintDragonRomSet.h"
#include <algorithm>
namespace board_saintdragon {

 
 
   
   
   
    

static void assign(std::vector<u8>& d,const unsigned char* p,std::size_t n){d.assign(p,p+n);}
static void interleave(std::vector<u8>& d,const unsigned char* even,const unsigned char* odd,std::size_t n,std::size_t total){
 d.assign(total,0x00); for(std::size_t i=0;i<n;i++){d[i*2]=even[i];d[i*2+1]=odd[i];}}
static void appendAt(std::vector<u8>& d,std::size_t at,const unsigned char* p,std::size_t n){std::copy(p,p+n,d.begin()+at);}
bool loadEmbeddedSaintDragonROM(SaintDragonRomSet& o,std::string& e){
 interleave(o.maincpu,r_jsd02_start,r_jsd01_start,0x20000,0x80000);
 interleave(o.audiocpu,r_jsd05_start,r_jsd06_start,0x10000,0x20000);
 o.scroll1.assign(0x80000,0x00); appendAt(o.scroll1,0,r_jsd11_start,0x20000);appendAt(o.scroll1,0x20000,r_jsd12_start,0x20000);appendAt(o.scroll1,0x40000,r_jsd13_start,0x20000);appendAt(o.scroll1,0x60000,r_jsd14_start,0x20000);
 o.scroll2.assign(0x80000,0x00); appendAt(o.scroll2,0,r_jsd15_start,0x20000);appendAt(o.scroll2,0x20000,r_jsd16_start,0x20000);appendAt(o.scroll2,0x40000,r_jsd17_start,0x20000);appendAt(o.scroll2,0x60000,r_jsd18_start,0x20000);
 o.scroll3.assign(0x20000,0x00); appendAt(o.scroll3,0,r_jsd19_start,0x10000);
 o.sprites.assign(0x80000,0x00); appendAt(o.sprites,0,r_jsd20_start,0x20000);appendAt(o.sprites,0x20000,r_jsd21_start,0x20000);appendAt(o.sprites,0x40000,r_jsd22_start,0x20000);appendAt(o.sprites,0x60000,r_jsd23_start,0x20000);
 o.oki1.assign(0x40000,0x00);appendAt(o.oki1,0,r_jsd09_start,0x20000);appendAt(o.oki1,0x20000,r_jsd10_start,0x20000);
 o.oki2.assign(0x40000,0x00);appendAt(o.oki2,0,r_jsd07_start,0x20000);appendAt(o.oki2,0x20000,r_jsd08_start,0x20000);
 assign(o.priorityProm,r_prom_start,0x200); return o.valid(e);
}
}
