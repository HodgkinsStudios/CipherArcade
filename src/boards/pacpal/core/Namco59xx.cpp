// Created by Jacob Hodgkins
#include "Namco59xx.h"
namespace board_pacpal {
Namco59xx::Namco59xx(){reset();}
void Namco59xx::reset(){ram_.fill(0);resetLineAsserted();}
void Namco59xx::deviceReset(){ram_.fill(0);resetLineAsserted();}
void Namco59xx::resetLineAsserted(){
 // The 59XX mode used by Pac & Pal has no coin/credit accumulator state.
 // Physical /RESET does not erase the external 16-nibble interface RAM;
 // deviceReset() handles the host-visible RAM clear performed by device reset.
}
u8 Namco59xx::inputPort(const SuperPacInput& in,bool sel,int p)const{
 switch(p){
  case 0:return sel?u8((in.dsw2()>>4)&15):u8(in.dsw2()&15);
  case 1:return in.dsw1()&15;
  case 2:return u8((in.dsw1()>>4)&15);
  default:return in.dsw0()&15;
 }
}
void Namco59xx::run(SuperPacInput& in,bool& sel){
 const int mode=ram_[8]&15;
 switch(mode){
  case 0:break;
  case 3:
   // MAME namco59xx_device mode 3 (Pac & Pal chip #1): the 59XX writes
   // its four active-low input groups to interface RAM 4..7 in 0,2,1,3 order.
   ram_[4]=u8((~inputPort(in,sel,0))&15);
   ram_[5]=u8((~inputPort(in,sel,2))&15);
   ram_[6]=u8((~inputPort(in,sel,1))&15);
   ram_[7]=u8((~inputPort(in,sel,3))&15);
   break;
  default:break;
 }
}
}
