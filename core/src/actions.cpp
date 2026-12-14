#include "arcade.hpp"
#include <cipherarcade/metadata.hpp>
namespace arcade {
static const char* actions[]={"Up","Down","Left","Right","Action 1","Coin","Start","Action 2","Action 3"};
std::string actionName(const std::string& g,int a){
 if(a<0||a>=9)return "Unused";
 if(g=="tetris"){if(a==0||a==4||a==6)return "Rotate / Start";if(a==1)return "Soft drop";}
 if(g=="qbert"&&a<4){const char* n[]={"Up-right","Down-left","Up-left","Down-right"};return n[a];}
 if(g=="poleposition"||g=="polepositionii"){const char* n[]={"Accelerator","Brake","Steer left","Steer right","Unused","Coin","Gear change","Unused","Unused"};return n[a];}
 if(g=="missilecommand"){if(a==4)return "Fire left";if(a==7)return "Fire centre";if(a==8)return "Fire right";}
 if(g=="professorpacman"){if(a==4)return "Answer A";if(a==7)return "Answer B";if(a==8)return "Answer C";}
 if(g=="scramble"||g=="xevious"){if(a==4)return "Fire";if(a==7)return "Bomb";}
 if(g=="bubblebobble"){if(a==4)return "Bubble";if(a==7)return "Jump";}
 if(g=="pacland"||g=="mariobros"||g=="donkeykong"||g=="flicky"){if(a==4)return "Jump";}
 if(g=="burgertime"&&a==4)return "Pepper";
 if(g=="digdug"&&a==4)return "Pump";
 if(g=="digdugii"&&a==4)return "Pump";
 if(g=="digdugii"&&a==7)return "Drill";
 if(g=="pengo"&&a==4)return "Push / crush";
 if(g=="mappy"&&a==4)return "Door";
 if(g=="donkeykong3"&&a==4)return "Spray";
 if(g=="pacmania"&&a==4)return "Jump";
 if(g=="superpacman"&&a==4)return "Super speed";
 if(g=="tapper"&&a==4)return "Serve";
 if(g=="kungfumaster"){if(a==4)return "Punch";if(a==7)return "Kick";}
 if(g=="centipede"||g=="millipede"||g=="missilecommand"){const char* n[]={"Trackball up","Trackball down","Trackball left","Trackball right"};if(a<4)return n[a];}
 // Expose only signals routed by each driver. Both player profiles remain present.
 static const std::map<std::string,std::string> slots={
 {"pacman","012356"},{"pacmanplus","012356"},{"spaceinvaders","23456"},{"frogger","012356"},{"jrpacman","012356"},{"mspacman","012356"},{"naughtymouse","012356"},{"qbert","012356"},
 {"bubblebobble","234567"},{"flicky","23456"},{"galaga","23456"},{"galaxian","23456"},{"mariobros","23456"},{"pacland","23456"},{"professorpacman","45678"},
 {"digdugii","01234567"},{"dokidokipenguinland","01234567"},{"elevatoraction","01234567"},{"kungfumaster","01234567"},{"qix","01234567"},{"rainbowislands","01234567"},{"saintdragon","01234567"},{"scramble","01234567"},{"xevious","01234567"},{"missilecommand","012345678"}};
 auto it=slots.find(g);if((it!=slots.end()?it->second:std::string("0123456")).find(char('0'+a))==std::string::npos)return "Unused";
 return actions[a];
}
std::pair<int,int> displayAspect(const std::string& game,int width,int height){
 if(game=="flicky"||game=="mariobros")return {4,3};
 if(game=="xevious")return {3,4};
 return {width,height};
}
}
