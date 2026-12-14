#pragma once
#include <cipherarcade/export.h>
#include <array>
#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <vector>
namespace arcade {
using Bytes=std::vector<uint8_t>;
using RomSet=std::map<std::string,Bytes>;
struct Game {std::string id,name;};
extern CA_API const std::vector<Game> games;
struct Match {std::string id;RomSet roms;};
CA_API Match verify(const std::string& path);
struct Controls {bool up=false,down=false,left=false,right=false,fire=false,coin=false,start=false,fire2=false,fire3=false;bool steeringValid=false,acceleratorValid=false,brakeValid=false;int steering=0,accelerator=0,brake=0,mouseX=0,mouseY=0;uint8_t service=0;};
CA_API std::string actionName(const std::string& game, int action);
using Players=std::array<Controls,2>;
struct CA_API Machine {virtual ~Machine()=default;virtual void reset()=0;virtual bool persistent()const{return false;}virtual void loadPersistent(const std::string&){}virtual void savePersistent(const std::string&){}virtual void frame()=0;virtual void input(const Players&)=0;virtual const std::vector<uint32_t>& pixels()const=0;virtual int width()const=0;virtual int height()const=0;virtual double hz()const=0;virtual int pixelWidth()const{return width();}virtual int pixelHeight()const{return height();}virtual int audioChannels()const{return 1;}virtual int audioRate()const{return 192000;}virtual std::vector<int16_t> audio()=0;};
CA_API std::unique_ptr<Machine> create(const Match&);
}
