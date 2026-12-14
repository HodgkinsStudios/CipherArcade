// Created by Jacob Hodgkins
#include "Namco56xx.h"
namespace board_pacpal {
Namco56xx::Namco56xx(){reset();}
void Namco56xx::reset(){
 ram_.fill(0);lastcoins_=lastbuttons_=0;output_a_=0;resetLineAsserted();
}
void Namco56xx::deviceReset(){
 // MAME's namcoio device_reset clears the 16 nibbles, then pulses /RESET.
 // The external reset input itself does not clear RAM or the edge-history latches.
 ram_.fill(0);resetLineAsserted();
}
void Namco56xx::resetLineAsserted(){
 credits_=0;coins_[0]=coins_[1]=0;
 coinsPerCred_[0]=coinsPerCred_[1]=1;
 credsPerCoin_[0]=credsPerCoin_[1]=1;
}
u8 Namco56xx::inputPort(SuperPacInput& in,bool dipChip,bool sel,int p)const{
 if(!dipChip){switch(p){case 0:return in.coins();case 1:return in.p1();case 2:return in.p2();default:return in.buttons();}}
 switch(p){case 0:return sel?u8((in.dsw2()>>4)&15):u8(in.dsw2()&15);case 1:return in.dsw1()&15;case 2:return u8((in.dsw1()>>4)&15);default:return in.dsw0()&15;}
}
void Namco56xx::handleCoins(SuperPacInput& in,bool dipChip,bool sel){
 int val=(~inputPort(in,dipChip,sel,0))&15;int toggled=val^lastcoins_;lastcoins_=u8(val);int add=0,sub=0;
 if(val&toggled&1){++coins_[0];if(coins_[0]>=(coinsPerCred_[0]&7)){add=credsPerCoin_[0]-(coinsPerCred_[0]>>3);coins_[0]-=coinsPerCred_[0]&7;}else if(coinsPerCred_[0]&8)add=1;}
 if(val&toggled&2){++coins_[1];if(coins_[1]>=(coinsPerCred_[1]&7)){add=credsPerCoin_[1]-(coinsPerCred_[1]>>3);coins_[1]-=coinsPerCred_[1]&7;}else if(coinsPerCred_[1]&8)add=1;}
 if(val&toggled&8)add=1;
 val=(~inputPort(in,dipChip,sel,3))&15;toggled=val^lastbuttons_;lastbuttons_=u8(val);
 if((ram_[9]&15)==0){if((val&toggled&4)&&credits_>=1)sub=1;else if((val&toggled&8)&&credits_>=2)sub=2;}
 credits_+=add-sub;
 ram_[0]=u8((credits_/10)&15);ram_[1]=u8(credits_%10);
 if(add) ram_[2]=u8(add&15);
 if(sub) ram_[3]=u8(sub&15);
 ram_[4]=u8((~inputPort(in,dipChip,sel,1))&15);
 int button=((val&5)<<1)|(val&toggled&5);ram_[5]=u8(button&15);
 ram_[6]=u8((~inputPort(in,dipChip,sel,2))&15);button=(val&10)|((val&toggled&10)>>1);ram_[7]=u8(button&15);
}
void Namco56xx::run(SuperPacInput& in,bool dipChip,bool& sel){
 const int mode=ram_[8]&15;
 switch(mode){
  case 0: break;
  case 1:
   for(int p=0;p<4;++p)ram_[p]=u8((~inputPort(in,dipChip,sel,p))&15);
   if(dipChip)sel=(ram_[9]&1)!=0; // output pin 13 selects the DIP mux on the second 56XX where wired.
   else output_a_=ram_[9]&15; // Pac & Pal wires chip #0 output A to lamps/coin bookkeeping.
   break;
  case 2:
   coinsPerCred_[0]=ram_[9]&15;credsPerCoin_[0]=ram_[10]&15;coinsPerCred_[1]=ram_[11]&15;credsPerCoin_[1]=ram_[12]&15;
   break;
  case 4:
   handleCoins(in,dipChip,sel);
   break;
  case 7:
   ram_[2]=0x0e;ram_[7]=0x06;
   break;
  case 8:{
   int sum=0;for(int i=9;i<16;++i)sum+=ram_[i]&15;ram_[0]=u8((sum>>4)&15);ram_[1]=u8(sum&15);break;
  }
  case 9:{
   bool mux=sel;
   if(dipChip)mux=false;
   for(int p=0;p<4;++p)ram_[p*2]=u8((~inputPort(in,dipChip,mux,p))&15);
   if(dipChip)mux=true;
   for(int p=0;p<4;++p)ram_[p*2+1]=u8((~inputPort(in,dipChip,mux,p))&15);
   if(dipChip)sel=true;
   break;
  }
  default: break;
 }
}
}
