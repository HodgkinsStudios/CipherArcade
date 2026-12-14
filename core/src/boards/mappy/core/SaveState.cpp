// Created by Jacob Hodgkins
#include "SaveState.h"
#include "Emulator.h"
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <limits>
#include <vector>

namespace board_mappy {
namespace {

struct Writer {
    std::vector<unsigned char> data;
    void u8v(u8 v){data.push_back(v);}    
    void boolv(bool v){u8v(v?1:0);}    
    void u16v(u16 v){u8v(u8(v));u8v(u8(v>>8));}
    void u32v(u32 v){for(int i=0;i<4;++i)u8v(u8(v>>(8*i)));}
    void u64v(u64 v){for(int i=0;i<8;++i)u8v(u8(v>>(8*i)));}
    void i32v(int v){u32v(static_cast<u32>(v));}
    template<std::size_t N> void bytes(const std::array<u8,N>& a){data.insert(data.end(),a.begin(),a.end());}
};

struct Reader {
    const std::vector<unsigned char>& data; std::size_t p; bool ok;
    Reader(const std::vector<unsigned char>& d):data(d),p(0),ok(true){}
    u8 u8v(){if(p>=data.size()){ok=false;return 0;}return data[p++];}
    bool boolv(){u8 v=u8v();if(v>1)ok=false;return v!=0;}
    u16 u16v(){u16 v=u8v();v|=u16(u8v())<<8;return v;}
    u32 u32v(){u32 v=0;for(int i=0;i<4;++i)v|=u32(u8v())<<(8*i);return v;}
    u64 u64v(){u64 v=0;for(int i=0;i<8;++i)v|=u64(u8v())<<(8*i);return v;}
    int i32v(){return static_cast<int>(static_cast<std::int32_t>(u32v()));}
    template<std::size_t N> void bytes(std::array<u8,N>& a){for(std::size_t i=0;i<N;++i)a[i]=u8v();}
};

u32 crc32(const unsigned char* data,std::size_t n){
    u32 crc=0xffffffffu;
    for(std::size_t i=0;i<n;++i){crc^=data[i];for(int b=0;b<8;++b)crc=(crc>>1)^(0xedb88320u&static_cast<u32>(-(static_cast<int>(crc&1u))));}
    return ~crc;
}

void writeCpu(Writer&w,const M6809State&s){
    w.u16v(s.pc);w.u16v(s.s);w.u16v(s.u);w.u16v(s.x);w.u16v(s.y);
    w.u8v(s.a);w.u8v(s.b);w.u8v(s.dp);w.u8v(s.cc);w.u64v(s.cycles);
    w.boolv(s.irqLine);w.boolv(s.resetLine);w.boolv(s.syncWaiting);w.boolv(s.cwaiWaiting);
    w.u64v(s.instructions);w.u64v(s.illegalOpcodes);
}
bool readCpu(Reader&r,M6809State&s){
    s.pc=r.u16v();s.s=r.u16v();s.u=r.u16v();s.x=r.u16v();s.y=r.u16v();
    s.a=r.u8v();s.b=r.u8v();s.dp=r.u8v();s.cc=r.u8v();s.cycles=r.u64v();
    s.irqLine=r.boolv();s.resetLine=r.boolv();s.syncWaiting=r.boolv();s.cwaiWaiting=r.boolv();
    s.instructions=r.u64v();s.illegalOpcodes=r.u64v();return r.ok;
}
void writeIo(Writer&w,const Namco58xxState&s){
    w.bytes(s.ram);w.i32v(s.credits);w.u8v(s.lastcoins);w.u8v(s.lastbuttons);
    for(int i=0;i<2;++i){w.i32v(s.coins[i]);w.i32v(s.coinsPerCred[i]);w.i32v(s.credsPerCoin[i]);}
}
bool readIo(Reader&r,Namco58xxState&s){
    r.bytes(s.ram);s.credits=r.i32v();s.lastcoins=r.u8v();s.lastbuttons=r.u8v();
    for(int i=0;i<2;++i){s.coins[i]=r.i32v();s.coinsPerCred[i]=r.i32v();s.credsPerCoin[i]=r.i32v();}return r.ok;
}
void writeBus(Writer&w,const BusStateSnapshot&s){
    w.bytes(s.video);w.bytes(s.work);w.bytes(s.sound);writeIo(w,s.io0);writeIo(w,s.io1);
    w.boolv(s.dip_select);w.boolv(s.main_irq);w.boolv(s.sub_irq);w.boolv(s.flip);w.boolv(s.sound_enable);w.boolv(s.io_reset);w.boolv(s.sub_reset);
    w.i32v(s.scroll);w.u64v(s.watchdog_writes);
}
bool readBus(Reader&r,BusStateSnapshot&s){
    r.bytes(s.video);r.bytes(s.work);r.bytes(s.sound);if(!readIo(r,s.io0)||!readIo(r,s.io1))return false;
    s.dip_select=r.boolv();s.main_irq=r.boolv();s.sub_irq=r.boolv();s.flip=r.boolv();s.sound_enable=r.boolv();s.io_reset=r.boolv();s.sub_reset=r.boolv();
    s.scroll=r.i32v();s.watchdog_writes=r.u64v();return r.ok;
}
void writeInputState(Writer&w,const InputState&s){
#define WB(x) w.boolv(s.x)
    WB(p1_up);WB(p1_down);WB(p1_left);WB(p1_right);WB(p1_button);
    WB(p2_up);WB(p2_down);WB(p2_left);WB(p2_right);WB(p2_button);
    WB(coin1);WB(coin2);WB(start1);WB(start2);WB(service1);WB(service_test);WB(rack_advance);WB(cocktail_cabinet);
#undef WB
}
bool readInputState(Reader&r,InputState&s){
#define RB(x) s.x=r.boolv()
    RB(p1_up);RB(p1_down);RB(p1_left);RB(p1_right);RB(p1_button);
    RB(p2_up);RB(p2_down);RB(p2_left);RB(p2_right);RB(p2_button);
    RB(coin1);RB(coin2);RB(start1);RB(start2);RB(service1);RB(service_test);RB(rack_advance);RB(cocktail_cabinet);
#undef RB
    return r.ok;
}
void writeAudio(Writer&w,const MappyAudioCoreStateSnapshot&s){
    w.boolv(s.enabled);w.bytes(s.registers);
    for(std::size_t i=0;i<s.voices.size();++i){w.u32v(s.voices[i].frequency);w.u32v(s.voices[i].counter);w.u8v(s.voices[i].waveform);w.u8v(s.voices[i].volume);}
    w.u32v(s.cycle_remainder);w.u64v(s.samples_generated);
}
bool readAudio(Reader&r,MappyAudioCoreStateSnapshot&s){
    s.enabled=r.boolv();r.bytes(s.registers);
    for(std::size_t i=0;i<s.voices.size();++i){s.voices[i].frequency=r.u32v();s.voices[i].counter=r.u32v();s.voices[i].waveform=r.u8v();s.voices[i].volume=r.u8v();}
    s.cycle_remainder=r.u32v();s.samples_generated=r.u64v();return r.ok;
}
void serializeRuntime(Writer&w,const EmulatorRuntimeStateSnapshot&s){
    w.boolv(s.rom_loaded);writeCpu(w,s.main_cpu);writeCpu(w,s.sub_cpu);writeBus(w,s.bus);writeAudio(w,s.audio);
    writeInputState(w,s.input.state);w.u8v(s.input.dsw1);w.u8v(s.input.dsw2);
    w.u64v(s.frame_counter);w.u64v(s.last_watchdog_writes);w.u32v(s.watchdog_age_vblanks);w.u64v(s.main_deadline);w.u64v(s.sub_deadline);
}
bool deserializeRuntime(Reader&r,EmulatorRuntimeStateSnapshot&s){
    s.rom_loaded=r.boolv();if(!readCpu(r,s.main_cpu)||!readCpu(r,s.sub_cpu)||!readBus(r,s.bus)||!readAudio(r,s.audio))return false;
    if (!readInputState(r, s.input.state)) return false;
    s.input.dsw1 = r.u8v();
    s.input.dsw2 = r.u8v();
    s.frame_counter=r.u64v();s.last_watchdog_writes=r.u64v();s.watchdog_age_vblanks=r.u32v();s.main_deadline=r.u64v();s.sub_deadline=r.u64v();return r.ok;
}

void appendU32(std::vector<unsigned char>&o,u32 v){for(int i=0;i<4;++i)o.push_back(u8(v>>(8*i)));}
u32 readU32At(const std::vector<unsigned char>&d,std::size_t p){return u32(d[p])|(u32(d[p+1])<<8)|(u32(d[p+2])<<16)|(u32(d[p+3])<<24);}

} // namespace

bool SaveStateFile::save(const Emulator& emulator,const std::string& path,std::string& error){
    error.clear();
    if(!emulator.romLoaded()){error="No Mappy ROM is loaded.";return false;}
    const EmulatorRuntimeStateSnapshot state=emulator.captureRuntimeStateSnapshot();
    Writer payload;serializeRuntime(payload,state);
    const std::vector<u32>&fb=emulator.video().framebuffer();
    payload.u32v(static_cast<u32>(fb.size()));
    for(std::size_t i=0;i<fb.size();++i)payload.u32v(fb[i]);

    std::vector<unsigned char> file;
    const char magic[8]={'M','A','P','S','T','A','T','E'};
    file.insert(file.end(),magic,magic+8);
    appendU32(file,1u);
    appendU32(file,static_cast<u32>(payload.data.size()));
    appendU32(file,crc32(payload.data.data(),payload.data.size()));
    file.insert(file.end(),payload.data.begin(),payload.data.end());

    const std::string temp=path+".tmp";
    std::ofstream out(temp.c_str(),std::ios::binary|std::ios::trunc);
    if(!out){error="Could not create Mappy save state: "+temp;return false;}
    out.write(reinterpret_cast<const char*>(file.data()),static_cast<std::streamsize>(file.size()));out.close();
    if(!out){std::remove(temp.c_str());error="Failed while writing Mappy save state.";return false;}
    if(std::rename(temp.c_str(),path.c_str())!=0){std::remove(temp.c_str());error="Could not replace Mappy save-state file.";return false;}
    return true;
}

bool SaveStateFile::load(Emulator& emulator,const std::string& path,std::string& error){
    error.clear();
    std::ifstream in(path.c_str(),std::ios::binary);
    if(!in){error="Mappy save state does not exist: "+path;return false;}
    std::vector<unsigned char>d((std::istreambuf_iterator<char>(in)),std::istreambuf_iterator<char>());
    if(d.size()<20){error="Mappy save state is truncated.";return false;}
    const char magic[8]={'M','A','P','S','T','A','T','E'};
    if(std::memcmp(d.data(),magic,8)!=0){error="Not a Mappy Arcade save state.";return false;}
    const u32 version=readU32At(d,8),size=readU32At(d,12),expected=readU32At(d,16);
    if(version!=1){error="Unsupported Mappy save-state version.";return false;}
    if(static_cast<u64>(size)+20ULL!=d.size()){error="Mappy save-state size is invalid.";return false;}
    if(crc32(d.data()+20,size)!=expected){error="Mappy save-state checksum failed.";return false;}
    std::vector<unsigned char>p(d.begin()+20,d.end());Reader r(p);EmulatorRuntimeStateSnapshot state;
    if(!deserializeRuntime(r,state)){error="Mappy save-state machine data is malformed.";return false;}
    const u32 count=r.u32v();
    const u32 expectedPixels=static_cast<u32>(MappyVideo::NativeWidth*MappyVideo::NativeHeight);
    if(!r.ok||count!=expectedPixels){error="Mappy save-state video data is invalid.";return false;}
    std::vector<u32>fb;fb.reserve(count);for(u32 i=0;i<count;++i)fb.push_back(r.u32v());
    if(!r.ok||r.p!=p.size()){error="Mappy save state contains malformed trailing data.";return false;}
    if(!emulator.restoreRuntimeStateSnapshot(state)){error="Mappy save state is incompatible with the current machine.";return false;}
    if(!emulator.video().restoreDisplayFramebuffer(fb)){error="Could not restore the Mappy display frame.";return false;}
    return true;
}

} // namespace board_mappy
