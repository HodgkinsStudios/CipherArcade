// Created by Jacob Hodgkins

#include "NamcoIO.h"
#include "../input/DigDug2Input.h"
namespace board_digdugii {
NamcoIO::NamcoIO(Type t,DigDug2Input& in,bool p):type_(t),input_(in),playerChip_(p),reset_(true),dipSelect_(false){resetDevice();}
void NamcoIO::resetDevice(){ram_.fill(0);credits_=0;coins_[0]=coins_[1]=0;coinsPerCredit_[0]=coinsPerCredit_[1]=1;creditsPerCoin_[0]=creditsPerCoin_[1]=1;lastCoins_=lastButtons_=0;dipSelect_=false;}
void NamcoIO::setReset(bool a){reset_=a;if(a){credits_=0;coins_[0]=coins_[1]=0;coinsPerCredit_[0]=coinsPerCredit_[1]=1;creditsPerCoin_[0]=creditsPerCoin_[1]=1;lastCoins_=lastButtons_=0;}}
u8 NamcoIO::inputNibble(int i) const {
    if(playerChip_){switch(i&3){case 0:return input_.coinPort()&0xf;case 1:return input_.p1Port()&0xf;case 2:return input_.p2Port()&0xf;default:return input_.buttonPort()&0xf;}}
    switch(i&3){case 0:return static_cast<u8>((dipSelect_?(input_.dsw2()>>4):input_.dsw2())&0xf);case 1:return input_.dsw1()&0xf;case 2:return (input_.dsw1()>>4)&0xf;default:return input_.dsw0()&0xf;}
}
void NamcoIO::outputNibble(int i,u8 v){if(!playerChip_ && i==0)dipSelect_=(v&1)!=0;}
void NamcoIO::handleCoins(int swap){
    int add=0,sub=0;u8 val=static_cast<u8>((~inputNibble(0))&0xf);u8 toggled=val^lastCoins_;lastCoins_=val;
    if(val&toggled&1){coins_[0]++;if(coins_[0]>=(coinsPerCredit_[0]&7)){add=creditsPerCoin_[0]-(coinsPerCredit_[0]>>3);coins_[0]-=coinsPerCredit_[0]&7;}else if(coinsPerCredit_[0]&8)add=1;}
    if(val&toggled&2){coins_[1]++;if(coins_[1]>=(coinsPerCredit_[1]&7)){add=creditsPerCoin_[1]-(coinsPerCredit_[1]>>3);coins_[1]-=coinsPerCredit_[1]&7;}else if(coinsPerCredit_[1]&8)add=1;}
    if(val&toggled&8)add=1;
    val=static_cast<u8>((~inputNibble(3))&0xf);toggled=val^lastButtons_;lastButtons_=val;
    if((ram_[9]&0xf)==0){if(val&toggled&4){if(credits_>=1)sub=1;}else if(val&toggled&8){if(credits_>=2)sub=2;}}
    credits_+=add-sub;if(credits_<0)credits_=0;
    ram_[0^swap]=static_cast<u8>((credits_/10)&0xf);ram_[1^swap]=static_cast<u8>((credits_%10)&0xf);
    if(add)ram_[2^swap]=add&0xf;
    if(sub)ram_[3^swap]=sub&0xf;
    ram_[4]=static_cast<u8>((~inputNibble(1))&0xf);
    int button=((val&0x05)<<1)|(val&toggled&0x05);ram_[5]=button&0xf;
    ram_[6]=static_cast<u8>((~inputNibble(2))&0xf);
    button=(val&0x0a)|((val&toggled&0x0a)>>1);ram_[7]=button&0xf;
}
void NamcoIO::run56(){
    switch(ram_[8]&0xf){
        case 0:break;
        case 1:for(int i=0;i<4;i++)ram_[i]=static_cast<u8>((~inputNibble(i))&0xf);outputNibble(0,ram_[9]);outputNibble(1,ram_[10]);break;
        case 2:coinsPerCredit_[0]=ram_[9]&0xf;creditsPerCoin_[0]=ram_[10]&0xf;coinsPerCredit_[1]=ram_[11]&0xf;creditsPerCoin_[1]=ram_[12]&0xf;break;
        case 4:handleCoins(0);break;
        case 7:ram_[2]=0xe;ram_[7]=0x6;break;
        case 8:{int sum=0;for(int i=9;i<16;i++)sum+=ram_[i]&0xf;ram_[0]=(sum>>4)&0xf;ram_[1]=sum&0xf;break;}
        case 9:outputNibble(0,0);ram_[0]=static_cast<u8>((~inputNibble(0))&0xf);ram_[2]=static_cast<u8>((~inputNibble(1))&0xf);ram_[4]=static_cast<u8>((~inputNibble(2))&0xf);ram_[6]=static_cast<u8>((~inputNibble(3))&0xf);outputNibble(0,1);ram_[1]=static_cast<u8>((~inputNibble(0))&0xf);ram_[3]=static_cast<u8>((~inputNibble(1))&0xf);ram_[5]=static_cast<u8>((~inputNibble(2))&0xf);ram_[7]=static_cast<u8>((~inputNibble(3))&0xf);break;
        default:break;
    }
}
void NamcoIO::run58(){
    switch(ram_[8]&0xf){
        case 0:break;
        case 1:ram_[4]=static_cast<u8>((~inputNibble(0))&0xf);ram_[5]=static_cast<u8>((~inputNibble(1))&0xf);ram_[6]=static_cast<u8>((~inputNibble(2))&0xf);ram_[7]=static_cast<u8>((~inputNibble(3))&0xf);outputNibble(0,ram_[9]);outputNibble(1,ram_[10]);break;
        case 2:coinsPerCredit_[0]=ram_[9]&0xf;creditsPerCoin_[0]=ram_[10]&0xf;coinsPerCredit_[1]=ram_[11]&0xf;creditsPerCoin_[1]=ram_[12]&0xf;break;
        case 3:handleCoins(2);break;
        case 4:outputNibble(0,0);ram_[0]=static_cast<u8>((~inputNibble(0))&0xf);ram_[2]=static_cast<u8>((~inputNibble(1))&0xf);ram_[4]=static_cast<u8>((~inputNibble(2))&0xf);ram_[6]=static_cast<u8>((~inputNibble(3))&0xf);outputNibble(0,1);ram_[1]=static_cast<u8>((~inputNibble(0))&0xf);ram_[3]=static_cast<u8>((~inputNibble(1))&0xf);ram_[5]=static_cast<u8>((~inputNibble(2))&0xf);ram_[7]=static_cast<u8>((~inputNibble(3))&0xf);break;
        case 5:{auto next=[](int n){return (((n&1)?(n^0x90):n)>>1);};int n=((ram_[9]&0xf)*16+(ram_[10]&0xf))&0x7f;int seed=0x22;for(int i=0;i<n;i++)seed=next(seed);for(int i=1;i<8;i++){n=0;int rng=seed;if(rng&1)n^=~ram_[11];rng=next(rng);seed=rng;if(rng&1)n^=~ram_[10];rng=next(rng);if(rng&1)n^=~ram_[9];rng=next(rng);if(rng&1)n^=~ram_[15];rng=next(rng);if(rng&1)n^=~ram_[14];rng=next(rng);if(rng&1)n^=~ram_[13];rng=next(rng);if(rng&1)n^=~ram_[12];ram_[i]=static_cast<u8>((~n)&0xf);}ram_[0]=(ram_[9]==0xf)?0xf:0;break;}
        default:break;
    }
}
void NamcoIO::run(){if(reset_)return;if(type_==Type56)run56();else run58();}
}
