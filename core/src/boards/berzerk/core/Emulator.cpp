#include "Emulator.h"
#include "Timing.h"
#include "../rom/EmbeddedBerzerkROM.h"
#include <fstream>
#include <cstdio>
namespace board_berzerk {
Emulator::Emulator():rom_loaded_(false),machine_cycle_(0),frame_counter_(0),next_scanline_cycle_(BerzerkTiming::CpuCyclesPerScanline),current_scanline_(0){cpu_.connectBus(&bus_);cpu_.connectTimingObserver(this);bus_.connect(&audio_,&input_,&cpu_);}
bool Emulator::loadEmbeddedRomSet(std::string& err){BerzerkROMImage im;if(!loadEmbeddedBerzerkROM(im,err))return false;if(!bus_.installProgramROM(im.program)){err="Could not install Berzerk program ROM";return false;}speech_rom_=im.speech;rom_loaded_=true;powerCycle();err.clear();return true;}
void Emulator::resetMachine(bool cold){bus_.reset(cold);audio_.reset();audio_.setSpeechROM(speech_rom_);input_.releaseMomentaryInputs();cpu_.reset();machine_cycle_=0;frame_counter_=0;current_scanline_=0;next_scanline_cycle_=BerzerkTiming::CpuCyclesPerScanline;bus_.setV256(true);video_.render(bus_.videoRam(),bus_.colorRam());}
void Emulator::reset(){resetMachine(false);} void Emulator::powerCycle(){resetMachine(true);}
bool Emulator::loadNvramFile(const std::string& path,std::string& err){
    std::ifstream in(path.c_str(),std::ios::binary);
    if(!in){err.clear();return true;} // first run: constructor's all-zero NVRAM
    in.read(reinterpret_cast<char*>(bus_.nvramMutable().data()),bus_.nvramMutable().size());
    if(in.gcount()!=static_cast<std::streamsize>(bus_.nvramMutable().size())){err="Invalid Berzerk NVRAM file size";return false;}
    char extra=0;if(in.read(&extra,1)){err="Invalid Berzerk NVRAM file size";return false;}
    err.clear();return true;
}
bool Emulator::saveNvramFile(const std::string& path,std::string& err)const{
    const std::string temp=path+".tmp";
    std::ofstream out(temp.c_str(),std::ios::binary|std::ios::trunc);
    if(!out){err="Could not write Berzerk NVRAM";return false;}
    out.write(reinterpret_cast<const char*>(bus_.nvram().data()),bus_.nvram().size());out.close();
    if(!out){err="Could not finish writing Berzerk NVRAM";return false;}
    if(std::rename(temp.c_str(),path.c_str())!=0){std::remove(temp.c_str());err="Could not replace Berzerk NVRAM file";return false;}
    err.clear();return true;
}
void Emulator::rasterBoundary(){
    current_scanline_=(current_scanline_+1)%BerzerkTiming::VerticalTotal;
    const bool v256=(current_scanline_<BerzerkTiming::VisibleTop)||(current_scanline_>=BerzerkTiming::VisibleBottom);bus_.setV256(v256);
    if((current_scanline_==128||current_scanline_==256)&&bus_.irqEnabled())cpu_.requestIrq(0xfc);
    if((current_scanline_==16||current_scanline_==48||current_scanline_==80||current_scanline_==112||current_scanline_==144||current_scanline_==176||current_scanline_==208||current_scanline_==240)&&bus_.nmiEnabled())cpu_.requestNmi();
    // Berzerk has a CPU-drawn bitmap rather than hardware sprites.  The game
    // erases/redraws moving objects in bitmap/color RAM during vertical blank.
    // Present at the *start* of VBLANK (line 0x100), matching the raster's
    // visible-to-blank transition. Sampling later at line 0 can catch the
    // player halfway through that software redraw and produces a false 30 Hz
    // green/yellow flash even though the underlying emulation is otherwise
    // correct.
    if(current_scanline_==BerzerkTiming::VBlankStart)
        video_.render(bus_.videoRam(),bus_.colorRam());
    if(current_scanline_==0) ++frame_counter_;
    next_scanline_cycle_+=BerzerkTiming::CpuCyclesPerScanline;
}
void Emulator::onCpuTStates(int t){if(t<=0)return;u64 remain=(u64)t;while(remain){u64 until=next_scanline_cycle_-machine_cycle_;u64 d=remain<until?remain:until;if(d){audio_.tick((int)d);machine_cycle_+=d;remain-=d;}if(machine_cycle_==next_scanline_cycle_)rasterBoundary();}}
int Emulator::stepInstruction(){if(!rom_loaded_)return 0;return cpu_.step();}
void Emulator::runFrame(){if(!rom_loaded_)return;u64 target=frame_counter_+1;while(frame_counter_<target){if(stepInstruction()<=0)break;}}
void Emulator::runFrames(u64 n){for(u64 i=0;i<n&&rom_loaded_;++i)runFrame();}
} // namespace board_berzerk
