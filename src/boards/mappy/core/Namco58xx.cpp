// Created by Jacob Hodgkins
#include "Namco58xx.h"
namespace board_mappy {
Namco58xx::Namco58xx(){reset();}void Namco58xx::reset(){ram_.fill(0);credits_=0;lastcoins_=lastbuttons_=0;coins_[0]=coins_[1]=0;coinsPerCred_[0]=coinsPerCred_[1]=1;credsPerCoin_[0]=credsPerCoin_[1]=1;}
u8 Namco58xx::inputPort(MappyInput& in,bool dip,bool sel,int p)const{if(!dip){switch(p){case 0:return in.coins();case 1:return in.p1();case 2:return in.p2();default:return in.buttons();}}switch(p){case 0:return sel?((in.dsw2()>>4)&15):(in.dsw2()&15);case 1:return in.dsw1()&15;case 2:return (in.dsw1()>>4)&15;default:return in.dsw0()&15;}}
void Namco58xx::handleCoins(MappyInput& in){int val=(~in.coins())&15,toggled=val^lastcoins_,add=0,sub=0;lastcoins_=u8(val);for(int i=0;i<2;++i)if((val&toggled&(1<<i))!=0){coins_[i]++;int cpc=coinsPerCred_[i]&7;if(cpc==0)cpc=1;if(coins_[i]>=cpc){add=credsPerCoin_[i]-(coinsPerCred_[i]>>3);coins_[i]-=cpc;}else if(coinsPerCred_[i]&8)add=1;}if(val&toggled&8)add=1;val=(~in.buttons())&15;toggled=val^lastbuttons_;lastbuttons_=u8(val);if((ram_[9]&15)==0){if((val&toggled&4)&&credits_>=1)sub=1;else if((val&toggled&8)&&credits_>=2)sub=2;}credits_+=add-sub;if(credits_<0)credits_=0;ram_[2]=(credits_/10)&15;ram_[3]=credits_%10;if(add)ram_[0]=add&15;if(sub)ram_[1]=sub&15;ram_[4]=(~in.p1())&15;int button=((val&5)<<1)|(val&toggled&5);ram_[5]=button&15;ram_[6]=(~in.p2())&15;button=(val&10)|((val&toggled&10)>>1);ram_[7]=button&15;}
void Namco58xx::run(MappyInput& in,bool dip,bool& sel){const int mode=ram_[8]&15;switch(mode){case 0:break;case 1:for(int p=0;p<4;++p)ram_[4+p]=(~inputPort(in,dip,sel,p))&15;break;case 2:coinsPerCred_[0]=ram_[9]&15;credsPerCoin_[0]=ram_[10]&15;coinsPerCred_[1]=ram_[11]&15;credsPerCoin_[1]=ram_[12]&15;break;case 3:if(!dip)handleCoins(in);break;case 4:for(int s=0;s<2;++s){sel=s!=0;for(int p=0;p<4;++p)ram_[p*2+s]=(~inputPort(in,dip,sel,p))&15;}break;case 5:{auto next=[](int n){return (((n&1)?(n^0x90):n)>>1);};int n=((ram_[9]&15)*16+(ram_[10]&15))&0x7f,seed=0x22;for(int i=0;i<n;++i)seed=next(seed);for(int i=1;i<8;++i){n=0;int rng=seed;const int order[7]={11,10,9,15,14,13,12};for(int k=0;k<7;++k){if(rng&1)n^=~(ram_[order[k]]&15);rng=next(rng);if(k==0)seed=rng;}ram_[i]=(~n)&15;}ram_[0]=0;break;}default:break;}}
}

namespace board_mappy {
Namco58xxState Namco58xx::captureState() const {
    Namco58xxState s;
    s.ram = ram_;
    s.credits = credits_;
    s.lastcoins = lastcoins_;
    s.lastbuttons = lastbuttons_;
    for (int i = 0; i < 2; ++i) {
        s.coins[i] = coins_[i];
        s.coinsPerCred[i] = coinsPerCred_[i];
        s.credsPerCoin[i] = credsPerCoin_[i];
    }
    return s;
}
void Namco58xx::restoreState(const Namco58xxState& s) {
    ram_ = s.ram;
    credits_ = s.credits;
    lastcoins_ = s.lastcoins;
    lastbuttons_ = s.lastbuttons;
    for (int i = 0; i < 2; ++i) {
        coins_[i] = s.coins[i];
        coinsPerCred_[i] = s.coinsPerCred[i];
        credsPerCoin_[i] = s.credsPerCoin[i];
    }
}
} // namespace board_mappy
