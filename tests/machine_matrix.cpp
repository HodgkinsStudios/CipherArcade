#include <cipherarcade/arcade.hpp>
#include <archive.h>
#include <archive_entry.h>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <cmath>
#include <stdexcept>
#include <set>
namespace fs=std::filesystem;
using namespace arcade;
void check(bool ok,const char* err){if(!ok)throw std::runtime_error(err);}
void seven(const Match& m,const fs::path& path){
 auto a=std::unique_ptr<archive,decltype(&archive_write_free)>(archive_write_new(),archive_write_free);
 check(archive_write_set_format_7zip(a.get())==ARCHIVE_OK,"7z writer setup");check(archive_write_open_filename(a.get(),path.c_str())==ARCHIVE_OK,"7z writer open");int i=0;
 for(auto& [name,data]:m.roms){auto e=std::unique_ptr<archive_entry,decltype(&archive_entry_free)>(archive_entry_new(),archive_entry_free);auto n="renamed/subdir/chip_"+std::to_string(i++);archive_entry_set_pathname(e.get(),n.c_str());archive_entry_set_filetype(e.get(),AE_IFREG);archive_entry_set_perm(e.get(),0644);archive_entry_set_size(e.get(),data.size());check(archive_write_header(a.get(),e.get())==ARCHIVE_OK,"7z header");check(archive_write_data(a.get(),data.data(),data.size())==(la_ssize_t)data.size(),"7z data");}check(archive_write_close(a.get())==ARCHIVE_OK,"7z close");
}
void tick(Machine& m,int n){uint64_t samples=0;for(int i=0;i<n;i++){Players p{};p[0].coin=i>=10&&i<18;p[0].start=i>=30&&i<40;p[0].fire=i%8<4;p[0].fire2=i%11<4;p[0].left=i%50<25;p[1].right=i%40<20;m.input(p);m.frame();check(m.width()>0&&m.height()>0&&m.hz()>0,"invalid timing");check(m.pixels().size()==size_t(m.pixelWidth())*m.pixelHeight(),"invalid framebuffer extent");auto a=m.audio();check(a.size()%m.audioChannels()==0,"invalid PCM channels");samples+=a.size();}check(samples>0,"no PCM");}
int main(int argc,char** argv){if(argc!=3){std::cerr<<"usage: MachineMatrix ZIP_DIRECTORY TEMP_DIRECTORY\n";return 2;}fs::path base=argv[1],tmp=argv[2];fs::create_directories(tmp);int passes=0;std::unique_ptr<Machine> prev;for(auto& g:games){try{auto m=verify((base/(g.id+".zip")).string());check(m.id==g.id,"wrong ZIP match");auto z=tmp/(g.id+".7z");seven(m,z);auto m7=verify(z.string());check(m7.id==m.id&&m7.roms==m.roms,"7z mismatch");auto a=create(m7);tick(*a,120);a->reset();tick(*a,120);if(a->persistent()){auto p=tmp/(g.id+".bin");a->savePersistent(p.string());check(fs::file_size(p)>0,"persistent file empty");a->loadPersistent(p.string());auto q=tmp/(g.id+".roundtrip.bin");a->savePersistent(q.string());std::ifstream f(p,std::ios::binary),h(q,std::ios::binary);check(std::vector<char>((std::istreambuf_iterator<char>(f)),{})==std::vector<char>((std::istreambuf_iterator<char>(h)),{}),"persistence mismatch");fs::remove(p);fs::remove(q);}prev=std::move(a);auto again=create(m);tick(*again,60);prev=std::move(again);fs::remove(z);std::cout<<g.id<<" PASS chips="<<m.roms.size()<<" persistence="<<prev->persistent()<<std::endl;passes++;}catch(const std::exception& e){std::cout<<g.id<<" FAIL "<<e.what()<<std::endl;}}std::cout<<passes<<"/"<<games.size()<<" machine matrix PASS\n";return passes==(int)games.size()?0:1;}
