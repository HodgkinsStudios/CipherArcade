#include "SaveState.h"
#include "Emulator.h"
#include <cstdio>
#include <fstream>
#include <limits>
#include <vector>

namespace board_digdug {
namespace {
class Writer {
public:
    explicit Writer(std::ostream& o):o_(o),ok_(true){}
    void raw(const void* p,std::size_t n){o_.write(reinterpret_cast<const char*>(p),static_cast<std::streamsize>(n));ok_=ok_&&!!o_;}
    void u8v(u8 v){raw(&v,1);} void b(bool v){u8v(v?1:0);} 
    void u16v(u16 v){u8 x[2]={u8(v),u8(v>>8)};raw(x,2);} void u32v(u32 v){u8 x[4]={u8(v),u8(v>>8),u8(v>>16),u8(v>>24)};raw(x,4);} 
    void u64v(u64 v){for(int i=0;i<8;++i)u8v(u8(v>>(i*8)));} void i32v(int v){u32v(static_cast<u32>(v));}
    template<std::size_t N> void bytes(const std::array<u8,N>& a){raw(a.data(),N);} 
    void pixels(const std::vector<u32>& v){u32v(static_cast<u32>(v.size()));for(u32 x:v)u32v(x);} 
    void samples(const std::vector<s16>& v){u32v(static_cast<u32>(v.size()));for(s16 x:v)u16v(static_cast<u16>(x));}
    bool ok()const{return ok_;}
private: std::ostream& o_; bool ok_;
};
class Reader {
public:
    explicit Reader(std::istream& i):i_(i),ok_(true){}
    void raw(void* p,std::size_t n){i_.read(reinterpret_cast<char*>(p),static_cast<std::streamsize>(n));ok_=ok_&&!!i_;}
    u8 u8v(){u8 v=0;raw(&v,1);return v;} bool b(){return u8v()!=0;}
    u16 u16v(){u16 v=u8v();v|=u16(u8v())<<8;return v;} u32 u32v(){u32 v=0;for(int i=0;i<4;++i)v|=u32(u8v())<<(8*i);return v;}
    u64 u64v(){u64 v=0;for(int i=0;i<8;++i)v|=u64(u8v())<<(8*i);return v;} int i32v(){return static_cast<int>(u32v());}
    template<std::size_t N> void bytes(std::array<u8,N>& a){raw(a.data(),N);} 
    bool pixels(std::vector<u32>& v){u32 n=u32v();if(n>1000000u)return ok_=false;v.resize(n);for(u32&i:v)i=u32v();return ok_;}
    bool samples(std::vector<s16>& v){u32 n=u32v();if(n>1000000u)return ok_=false;v.resize(n);for(s16&i:v)i=static_cast<s16>(u16v());return ok_;}
    bool ok()const{return ok_;}
private: std::istream& i_; bool ok_;
};

u64 fnv(const std::vector<u8>& v,u64 h=1469598103934665603ULL){for(u8 b:v){h^=b;h*=1099511628211ULL;}return h;}
u64 romFingerprint(const Emulator& e){u64 h=fnv(e.romSet().mainProgramROM());h=fnv(e.romSet().subProgramROM(),h);return fnv(e.romSet().soundProgramROM(),h);}

void writeZ80(Writer&w,const Z80StateSnapshot&s){const Z80Registers&r=s.regs;w.u16v(r.af);w.u16v(r.bc);w.u16v(r.de);w.u16v(r.hl);w.u16v(r.af_alt);w.u16v(r.bc_alt);w.u16v(r.de_alt);w.u16v(r.hl_alt);w.u16v(r.ix);w.u16v(r.iy);w.u16v(r.sp);w.u16v(r.pc);w.u8v(r.i);w.u8v(r.r);w.b(r.iff1);w.b(r.iff2);w.u8v(r.interrupt_mode);w.b(s.halted);w.b(s.irq_pending);w.b(s.nmi_pending);w.u8v(s.irq_vector);w.i32v(s.ei_delay);w.u64v(s.total_cycles);w.u64v(s.instructions_executed);w.u16v(s.last_pc);w.u8v(s.last_opcode);w.i32v(s.step_tstates);w.u64v(s.timing_overruns);}
void readZ80(Reader&r,Z80StateSnapshot&s){Z80Registers&z=s.regs;z.af=r.u16v();z.bc=r.u16v();z.de=r.u16v();z.hl=r.u16v();z.af_alt=r.u16v();z.bc_alt=r.u16v();z.de_alt=r.u16v();z.hl_alt=r.u16v();z.ix=r.u16v();z.iy=r.u16v();z.sp=r.u16v();z.pc=r.u16v();z.i=r.u8v();z.r=r.u8v();z.iff1=r.b();z.iff2=r.b();z.interrupt_mode=r.u8v();s.halted=r.b();s.irq_pending=r.b();s.nmi_pending=r.b();s.irq_vector=r.u8v();s.ei_delay=r.i32v();s.total_cycles=r.u64v();s.instructions_executed=r.u64v();s.last_pc=r.u16v();s.last_opcode=r.u8v();s.step_tstates=r.i32v();s.timing_overruns=r.u64v();}
void writeBus(Writer&w,const BusStateSnapshot&s){w.bytes(s.ram0_video);w.bytes(s.ram0_work);w.bytes(s.object_ram);w.bytes(s.position_ram);w.bytes(s.flip_ram);w.bytes(s.misc_latch);w.bytes(s.video_latch);w.bytes(s.earom);w.u8v(s.earom_address);w.u8v(s.earom_data_latch);w.u8v(s.earom_control);w.b(s.earom_clock);w.u8v(s.io06_control);w.i32v(s.io51_lastcoins);w.i32v(s.io51_lastbuttons);w.i32v(s.io51_credits);for(int i=0;i<2;++i)w.i32v(s.io51_coins[i]);for(int i=0;i<2;++i)w.i32v(s.io51_coins_per_cred[i]);for(int i=0;i<2;++i)w.i32v(s.io51_creds_per_coin[i]);w.i32v(s.io51_in_count);w.i32v(s.io51_mode);w.i32v(s.io51_coincred_mode);w.i32v(s.io51_remap_joy);w.i32v(s.io53_count);w.u64v(s.io06_control_writes);w.u64v(s.io06_data_reads);w.u64v(s.io06_data_writes);w.u64v(s.watchdog_writes);w.u64v(s.coin_counter_pulses);w.b(s.coin_lockout);}
void readBus(Reader&r,BusStateSnapshot&s){r.bytes(s.ram0_video);r.bytes(s.ram0_work);r.bytes(s.object_ram);r.bytes(s.position_ram);r.bytes(s.flip_ram);r.bytes(s.misc_latch);r.bytes(s.video_latch);r.bytes(s.earom);s.earom_address=r.u8v();s.earom_data_latch=r.u8v();s.earom_control=r.u8v();s.earom_clock=r.b();s.io06_control=r.u8v();s.io51_lastcoins=r.i32v();s.io51_lastbuttons=r.i32v();s.io51_credits=r.i32v();for(int i=0;i<2;++i)s.io51_coins[i]=r.i32v();for(int i=0;i<2;++i)s.io51_coins_per_cred[i]=r.i32v();for(int i=0;i<2;++i)s.io51_creds_per_coin[i]=r.i32v();s.io51_in_count=r.i32v();s.io51_mode=r.i32v();s.io51_coincred_mode=r.i32v();s.io51_remap_joy=r.i32v();s.io53_count=r.i32v();s.io06_control_writes=r.u64v();s.io06_data_reads=r.u64v();s.io06_data_writes=r.u64v();s.watchdog_writes=r.u64v();s.coin_counter_pulses=r.u64v();s.coin_lockout=r.b();}
void writeInputState(Writer&w,const InputState&s){w.b(s.p1_up);w.b(s.p1_down);w.b(s.p1_left);w.b(s.p1_right);w.b(s.p1_button);w.b(s.p2_up);w.b(s.p2_down);w.b(s.p2_left);w.b(s.p2_right);w.b(s.p2_button);w.b(s.coin1);w.b(s.coin2);w.b(s.start1);w.b(s.start2);w.b(s.service1);w.b(s.service_test);w.b(s.rack_advance);w.b(s.cocktail_cabinet);}
void readInputState(Reader&r,InputState&s){s.p1_up=r.b();s.p1_down=r.b();s.p1_left=r.b();s.p1_right=r.b();s.p1_button=r.b();s.p2_up=r.b();s.p2_down=r.b();s.p2_left=r.b();s.p2_right=r.b();s.p2_button=r.b();s.coin1=r.b();s.coin2=r.b();s.start1=r.b();s.start2=r.b();s.service1=r.b();s.service_test=r.b();s.rack_advance=r.b();s.cocktail_cabinet=r.b();}
void writeInput(Writer&w,const PacmanInputStateSnapshot&s){writeInputState(w,s.state);w.u8v(s.dsw1);w.u8v(s.dsw2);} void readInput(Reader&r,PacmanInputStateSnapshot&s){readInputState(r,s.state);s.dsw1=r.u8v();s.dsw2=r.u8v();}
void writeAudio(Writer&w,const PacmanAudioStateSnapshot&s){w.b(s.enabled);w.bytes(s.registers);for(const auto&v:s.voices){w.u32v(v.frequency);w.u32v(v.accumulator);w.u8v(v.waveform);w.u8v(v.volume);}w.samples(s.samples);w.u32v(s.cycle_remainder);w.u64v(s.samples_generated);w.u64v(s.captured_sample_base_index);w.u64v(s.register_writes);w.u64v(s.nonzero_register_writes);}
void readAudio(Reader&r,PacmanAudioStateSnapshot&s){s.enabled=r.b();r.bytes(s.registers);for(auto&v:s.voices){v.frequency=r.u32v();v.accumulator=r.u32v();v.waveform=r.u8v();v.volume=r.u8v();}r.samples(s.samples);s.cycle_remainder=r.u32v();s.samples_generated=r.u64v();s.captured_sample_base_index=r.u64v();s.register_writes=r.u64v();s.nonzero_register_writes=r.u64v();}
void writeVideo(Writer&w,const DigDugVideoStateSnapshot&s){w.bytes(s.latch);w.pixels(s.framebuffer);} void readVideo(Reader&r,DigDugVideoStateSnapshot&s){r.bytes(s.latch);r.pixels(s.framebuffer);}
void writeSnapshot(Writer&w,const EmulatorStateSnapshot&s){w.b(s.rom_loaded);for(const auto&z:s.cpus)writeZ80(w,z);writeBus(w,s.bus);writeVideo(w,s.video);writeAudio(w,s.audio);writeInput(w,s.input);w.u64v(s.machine_cycle);w.u64v(s.frame_counter);for(u64 v:s.cpu_time)w.u64v(v);w.u64v(s.next_vblank);w.u64v(s.next_frame);w.u64v(s.next_sound_nmi);w.u64v(s.next_06_edge);w.u8v(s.last_06_control);w.b(s.io06_read_stretch);w.u64v(s.last_watchdog_writes);w.u32v(s.watchdog_age_frames);w.u64v(s.watchdog_reset_count);}
void readSnapshot(Reader&r,EmulatorStateSnapshot&s){s.rom_loaded=r.b();for(auto&z:s.cpus)readZ80(r,z);readBus(r,s.bus);readVideo(r,s.video);readAudio(r,s.audio);readInput(r,s.input);s.machine_cycle=r.u64v();s.frame_counter=r.u64v();for(u64&v:s.cpu_time)v=r.u64v();s.next_vblank=r.u64v();s.next_frame=r.u64v();s.next_sound_nmi=r.u64v();s.next_06_edge=r.u64v();s.last_06_control=r.u8v();s.io06_read_stretch=r.b();s.last_watchdog_writes=r.u64v();s.watchdog_age_frames=r.u32v();s.watchdog_reset_count=r.u64v();}
}

bool SaveStateFile::save(const Emulator& e,const std::string& path,std::string& error){error.clear();if(!e.romLoaded()){error="No Dig Dug ROM is loaded";return false;}const std::string tmp=path+".tmp";std::ofstream out(tmp.c_str(),std::ios::binary|std::ios::trunc);if(!out){error="Could not open save-state file for writing";return false;}Writer w(out);const char magic[8]={'D','I','G','S','T','A','T','E'};w.raw(magic,8);w.u32v(1);w.u64v(romFingerprint(e));writeSnapshot(w,e.captureStateSnapshot());out.flush();if(!w.ok()||!out){out.close();std::remove(tmp.c_str());error="Failed while writing save state";return false;}out.close();if(std::rename(tmp.c_str(),path.c_str())!=0){std::remove(tmp.c_str());error="Could not replace save-state file";return false;}return true;}
bool SaveStateFile::load(Emulator& e,const std::string& path,std::string& error){error.clear();if(!e.romLoaded()){error="No Dig Dug ROM is loaded";return false;}std::ifstream in(path.c_str(),std::ios::binary);if(!in){error="Save-state file does not exist";return false;}Reader r(in);char magic[8]={};r.raw(magic,8);const char want[8]={'D','I','G','S','T','A','T','E'};for(int i=0;i<8;++i)if(magic[i]!=want[i]){error="Not a Dig Dug Arcade save state";return false;}if(r.u32v()!=1){error="Unsupported Dig Dug save-state version";return false;}if(r.u64v()!=romFingerprint(e)){error="Save state belongs to a different Dig Dug ROM set";return false;}EmulatorStateSnapshot s;readSnapshot(r,s);if(!r.ok()){error="Save-state file is truncated or corrupt";return false;}if(s.video.framebuffer.size()!=static_cast<std::size_t>(DigDugVideo::NativeWidth*DigDugVideo::NativeHeight)){error="Save-state video payload is invalid";return false;}if(!e.restoreStateSnapshot(s)){error="Could not restore Dig Dug emulator state";return false;}return true;}
}
