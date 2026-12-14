#include "Z80CTC.h"
namespace board_tapper {
namespace { enum { INTEN=0x80, COUNTER=0x40, PRESCALE256=0x20, RISING=0x10, EXTTRIG=0x08, CONST=0x04, RESET=0x02, CTRL=0x01, WAIT=0x100 }; }
Z80CTC::Z80CTC(){reset();}
void Z80CTC::reset(){ vector_=0; for(auto& c:c_){c=Ch();} }
bool Z80CTC::activeEdge(const Ch& c,bool s) const { return ((c.mode&RISING)&&s)||(!(c.mode&RISING)&&!s); }
void Z80CTC::expire(int ch){ Ch& c=c_[ch]; c.down=c.tconst; if(c.mode&INTEN)c.pending=true; if(ch==0){trigger(1,true);trigger(1,false);} }
void Z80CTC::tick(int n){
    for(int ch=0;ch<4;++ch){ Ch& c=c_[ch]; if((c.mode&RESET)||(c.mode&COUNTER)||(c.mode&WAIT))continue; int div=(c.mode&PRESCALE256)?256:16; c.prescaleAccum+=n; while(c.prescaleAccum>=div){c.prescaleAccum-=div;if(--c.down==0)expire(ch);} }
}
void Z80CTC::trigger(int ch,bool state){ if(ch<0||ch>3)return; Ch& c=c_[ch]; if(state==c.ext)return; c.ext=state; if(!activeEdge(c,state))return; if((c.mode&WAIT)&&!(c.mode&COUNTER)){c.mode&=~WAIT;c.prescaleAccum=0;} c.mode&=~WAIT; if(c.mode&COUNTER){if(--c.down==0)expire(ch);} }
u8 Z80CTC::read(int ch) const { return static_cast<u8>(c_[ch&3].down==0x100?0:c_[ch&3].down); }
void Z80CTC::write(int ch,u8 d){ ch&=3; Ch& c=c_[ch]; if(c.mode&CONST){c.tconst=d?d:0x100;c.down=c.tconst;c.mode&=~CONST;c.mode&=~RESET;c.prescaleAccum=0;if(!(c.mode&COUNTER)&&(c.mode&EXTTRIG))c.mode|=WAIT;return;} if(!(d&CTRL)&&ch==0){vector_=d&0xf8;return;} if(d&CTRL){ if(!(d&INTEN))c.pending=false; c.mode=d; c.prescaleAccum=0; } }
bool Z80CTC::blockedByHigherService(int ch) const { for(int i=0;i<ch;++i)if(c_[i].inService)return true; return false; }
bool Z80CTC::irqLine() const { for(int i=0;i<4;++i){if(c_[i].inService)break;if(c_[i].pending)return true;}return false; }
u8 Z80CTC::acknowledge(){for(int i=0;i<4;++i){if(c_[i].inService)break;if(c_[i].pending){c_[i].pending=false;c_[i].inService=true;return static_cast<u8>(vector_+i*2);}}return vector_;}
void Z80CTC::reti(){for(int i=0;i<4;++i)if(c_[i].inService){c_[i].inService=false;break;}}
}
