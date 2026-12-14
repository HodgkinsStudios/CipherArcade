// Created by Jacob Hodgkins
#include "M6502.h"
#include <algorithm>
namespace board_centipede {
M6502::M6502():bus_(0),pc_(0),a_(0),x_(0),y_(0),s_(0xfd),p_(U|I),cycles_(0),irq_(false),jammed_(false){}
u8 M6502::rd(u16 a){return bus_?bus_->cpuRead(a):0xff;} void M6502::wr(u16 a,u8 v){if(bus_)bus_->cpuWrite(a,v);} u8 M6502::fetch(){return rd(pc_++);} u16 M6502::fetch16(){u8 l=fetch(),h=fetch();return u16(l)|(u16(h)<<8);} u16 M6502::read16(u16 a){u8 l=rd(a),h=rd(u16(a+1));return u16(l)|(u16(h)<<8);} void M6502::push(u8 v){wr(u16(0x100|s_),v);--s_;} u8 M6502::pop(){++s_;return rd(u16(0x100|s_));}
void M6502::setFlag(u8 f,bool on){if(on)p_|=f;else p_&=u8(~f);p_|=U;} void M6502::setNZ(u8 v){setFlag(Z,v==0);setFlag(N,(v&0x80)!=0);} 
u16 M6502::zp(){return fetch();} u16 M6502::zpx(){return u8(fetch()+x_);} u16 M6502::zpy(){return u8(fetch()+y_);} u16 M6502::abs(){return fetch16();} u16 M6502::abx(bool& c){u16 b=fetch16(),a=u16(b+x_);c=(b&0xff00)!=(a&0xff00);return a;} u16 M6502::aby(bool& c){u16 b=fetch16(),a=u16(b+y_);c=(b&0xff00)!=(a&0xff00);return a;} u16 M6502::izx(){u8 z=u8(fetch()+x_);return u16(rd(z))|(u16(rd(u8(z+1)))<<8);} u16 M6502::izy(bool& c){u8 z=fetch();u16 b=u16(rd(z))|(u16(rd(u8(z+1)))<<8);u16 a=u16(b+y_);c=(b&0xff00)!=(a&0xff00);return a;} u16 M6502::ind(){u16 p=fetch16();u8 l=rd(p);u16 ph=u16((p&0xff00)|u8(p+1));return u16(l)|(u16(rd(ph))<<8);} 
void M6502::adc(u8 v){
    const u8 carry=(p_&C)?1:0;
    if(p_&D){
        // Original NMOS 6502 decimal-mode flag behaviour.  In particular, Z is
        // based on the unadjusted binary result while N/V are derived before
        // the final high-nibble BCD correction.  Centipede relies on genuine
        // 6502 decimal arithmetic for bookkeeping.
        p_&=u8(~(N|V|Z|C));
        u8 al=u8((a_&0x0f)+(v&0x0f)+carry);
        if(al>9) al=u8(al+6);
        u8 ah=u8((a_>>4)+(v>>4)+(al>15));
        if(u8(a_+v+carry)==0) p_|=Z;
        else if(ah&8) p_|=N;
        if((~(a_^v)&(a_^u8(ah<<4))&0x80)!=0) p_|=V;
        if(ah>9) ah=u8(ah+6);
        if(ah>15) p_|=C;
        a_=u8((ah<<4)|(al&0x0f));
        p_|=U;
    }else{
        u16 sum=u16(a_)+u16(v)+carry;
        setFlag(V,(~(a_^v)&(a_^sum)&0x80)!=0);
        setFlag(C,sum>0xff);
        a_=u8(sum);
        setNZ(a_);
    }
}
void M6502::sbc(u8 v){
    const u8 borrow=(p_&C)?0:1;
    const u16 diff=u16(a_)-u16(v)-borrow;
    if(p_&D){
        p_&=u8(~(N|V|Z|C));
        // Keep the BCD nibbles as wrapping bytes, just like the NMOS core.
        // This also avoids C++ undefined behaviour from left-shifting a
        // negative signed temporary when a decimal borrow crosses a nibble.
        u8 al=u8(int(a_&0x0f)-int(v&0x0f)-int(borrow));
        u8 ah=u8(int(a_>>4)-int(v>>4)-(static_cast<int8_t>(al)<0?1:0));
        if(u8(diff)==0) p_|=Z;
        else if(diff&0x80) p_|=N;
        if(((a_^v)&(a_^diff)&0x80)!=0) p_|=V;
        if((diff&0xff00)==0) p_|=C;
        if(static_cast<int8_t>(al)<0) al=u8(al-6);
        if(static_cast<int8_t>(ah)<0) ah=u8(ah-6);
        a_=u8((u16(ah)<<4)|(al&0x0f));
        p_|=U;
    }else{
        setFlag(V,((a_^v)&(a_^diff)&0x80)!=0);
        setFlag(C,diff<0x100);
        a_=u8(diff);
        setNZ(a_);
    }
}
void M6502::cmp(u8 r,u8 v){u16 d=u16(r)-u16(v);setFlag(C,r>=v);setNZ(u8(d));}
void M6502::branch(bool cond,int& cyc){int8_t off=(int8_t)fetch();if(cond){u16 old=pc_;pc_=u16(pc_+off);cyc++;if((old&0xff00)!=(pc_&0xff00))cyc++;}}
void M6502::serviceIRQ(){push(u8(pc_>>8));push(u8(pc_));push(u8((p_&~B)|U));setFlag(I,true);pc_=read16(0xfffe);}
void M6502::reset(){a_=x_=y_=0;s_=0xfd;p_=U|I;irq_=false;jammed_=false;cycles_=0;pc_=read16(0xfffc);if(bus_)bus_->takeWaitCycles();}
M6502State M6502::state()const{M6502State s={pc_,a_,x_,y_,s_,p_,cycles_,irq_,jammed_};return s;}
int M6502::step(){if(jammed_)return 1;if(!bus_)return 0;int cyc=0;if(irq_ && !(p_&I)){serviceIRQ();cyc=7;}else{
 u8 op=fetch();bool c=false;u16 a=0;u8 v=0;switch(op){
#define RMW(expr) do{v=rd(a);const u8 oldv=v;wr(a,oldv);expr;wr(a,v);setNZ(v);}while(0)
 case 0x00: pc_++;push(u8(pc_>>8));push(u8(pc_));push(u8(p_|B|U));setFlag(I,true);pc_=read16(0xfffe);cyc=7;break;
 case 0x01:a=izx();a_|=rd(a);setNZ(a_);cyc=6;break; case 0x05:a=zp();a_|=rd(a);setNZ(a_);cyc=3;break; case 0x06:a=zp();RMW(setFlag(C,v&0x80);v<<=1);cyc=5;break; case 0x08:push(u8(p_|B|U));cyc=3;break; case 0x09:a_|=fetch();setNZ(a_);cyc=2;break; case 0x0a:setFlag(C,a_&0x80);a_<<=1;setNZ(a_);cyc=2;break; case 0x0d:a=abs();a_|=rd(a);setNZ(a_);cyc=4;break; case 0x0e:a=abs();RMW(setFlag(C,v&0x80);v<<=1);cyc=6;break;
 case 0x10:cyc=2;branch(!(p_&N),cyc);break; case 0x11:a=izy(c);a_|=rd(a);setNZ(a_);cyc=5+c;break; case 0x15:a=zpx();a_|=rd(a);setNZ(a_);cyc=4;break; case 0x16:a=zpx();RMW(setFlag(C,v&0x80);v<<=1);cyc=6;break; case 0x18:setFlag(C,false);cyc=2;break; case 0x19:a=aby(c);a_|=rd(a);setNZ(a_);cyc=4+c;break; case 0x1d:a=abx(c);a_|=rd(a);setNZ(a_);cyc=4+c;break; case 0x1e:a=abx(c);RMW(setFlag(C,v&0x80);v<<=1);cyc=7;break;
 case 0x20:a=abs();{u16 r=u16(pc_-1);push(u8(r>>8));push(u8(r));pc_=a;}cyc=6;break; case 0x21:a=izx();a_&=rd(a);setNZ(a_);cyc=6;break; case 0x24:a=zp();v=rd(a);setFlag(Z,(a_&v)==0);setFlag(N,v&0x80);setFlag(V,v&0x40);cyc=3;break; case 0x25:a=zp();a_&=rd(a);setNZ(a_);cyc=3;break; case 0x26:a=zp();RMW({bool oc=p_&C;setFlag(C,v&0x80);v=u8((v<<1)|(oc?1:0));});cyc=5;break; case 0x28:p_=u8((pop()&~B)|U);cyc=4;break; case 0x29:a_&=fetch();setNZ(a_);cyc=2;break; case 0x2a:{bool oc=p_&C;setFlag(C,a_&0x80);a_=u8((a_<<1)|(oc?1:0));setNZ(a_);}cyc=2;break; case 0x2c:a=abs();v=rd(a);setFlag(Z,(a_&v)==0);setFlag(N,v&0x80);setFlag(V,v&0x40);cyc=4;break; case 0x2d:a=abs();a_&=rd(a);setNZ(a_);cyc=4;break; case 0x2e:a=abs();RMW({bool oc=p_&C;setFlag(C,v&0x80);v=u8((v<<1)|(oc?1:0));});cyc=6;break;
 case 0x30:cyc=2;branch(p_&N,cyc);break; case 0x31:a=izy(c);a_&=rd(a);setNZ(a_);cyc=5+c;break; case 0x35:a=zpx();a_&=rd(a);setNZ(a_);cyc=4;break; case 0x36:a=zpx();RMW({bool oc=p_&C;setFlag(C,v&0x80);v=u8((v<<1)|(oc?1:0));});cyc=6;break; case 0x38:setFlag(C,true);cyc=2;break; case 0x39:a=aby(c);a_&=rd(a);setNZ(a_);cyc=4+c;break; case 0x3d:a=abx(c);a_&=rd(a);setNZ(a_);cyc=4+c;break; case 0x3e:a=abx(c);RMW({bool oc=p_&C;setFlag(C,v&0x80);v=u8((v<<1)|(oc?1:0));});cyc=7;break;
 case 0x40:p_=u8((pop()&~B)|U);{u8 l=pop(),h=pop();pc_=u16(l)|(u16(h)<<8);}cyc=6;break; case 0x41:a=izx();a_^=rd(a);setNZ(a_);cyc=6;break; case 0x45:a=zp();a_^=rd(a);setNZ(a_);cyc=3;break; case 0x46:a=zp();RMW(setFlag(C,v&1);v>>=1);cyc=5;break; case 0x48:push(a_);cyc=3;break; case 0x49:a_^=fetch();setNZ(a_);cyc=2;break; case 0x4a:setFlag(C,a_&1);a_>>=1;setNZ(a_);cyc=2;break; case 0x4c:pc_=abs();cyc=3;break; case 0x4d:a=abs();a_^=rd(a);setNZ(a_);cyc=4;break; case 0x4e:a=abs();RMW(setFlag(C,v&1);v>>=1);cyc=6;break;
 case 0x50:cyc=2;branch(!(p_&V),cyc);break; case 0x51:a=izy(c);a_^=rd(a);setNZ(a_);cyc=5+c;break; case 0x55:a=zpx();a_^=rd(a);setNZ(a_);cyc=4;break; case 0x56:a=zpx();RMW(setFlag(C,v&1);v>>=1);cyc=6;break; case 0x58:setFlag(I,false);cyc=2;break; case 0x59:a=aby(c);a_^=rd(a);setNZ(a_);cyc=4+c;break; case 0x5d:a=abx(c);a_^=rd(a);setNZ(a_);cyc=4+c;break; case 0x5e:a=abx(c);RMW(setFlag(C,v&1);v>>=1);cyc=7;break;
 case 0x60:{u8 l=pop(),h=pop();pc_=u16((u16(l)|(u16(h)<<8))+1);}cyc=6;break; case 0x61:a=izx();adc(rd(a));cyc=6;break; case 0x65:a=zp();adc(rd(a));cyc=3;break; case 0x66:a=zp();RMW({bool oc=p_&C;setFlag(C,v&1);v=u8((v>>1)|(oc?0x80:0));});cyc=5;break; case 0x68:a_=pop();setNZ(a_);cyc=4;break; case 0x69:adc(fetch());cyc=2;break; case 0x6a:{bool oc=p_&C;setFlag(C,a_&1);a_=u8((a_>>1)|(oc?0x80:0));setNZ(a_);}cyc=2;break; case 0x6c:pc_=ind();cyc=5;break; case 0x6d:a=abs();adc(rd(a));cyc=4;break; case 0x6e:a=abs();RMW({bool oc=p_&C;setFlag(C,v&1);v=u8((v>>1)|(oc?0x80:0));});cyc=6;break;
 case 0x70:cyc=2;branch(p_&V,cyc);break; case 0x71:a=izy(c);adc(rd(a));cyc=5+c;break; case 0x75:a=zpx();adc(rd(a));cyc=4;break; case 0x76:a=zpx();RMW({bool oc=p_&C;setFlag(C,v&1);v=u8((v>>1)|(oc?0x80:0));});cyc=6;break; case 0x78:setFlag(I,true);cyc=2;break; case 0x79:a=aby(c);adc(rd(a));cyc=4+c;break; case 0x7d:a=abx(c);adc(rd(a));cyc=4+c;break; case 0x7e:a=abx(c);RMW({bool oc=p_&C;setFlag(C,v&1);v=u8((v>>1)|(oc?0x80:0));});cyc=7;break;
 case 0x81:a=izx();wr(a,a_);cyc=6;break; case 0x84:a=zp();wr(a,y_);cyc=3;break; case 0x85:a=zp();wr(a,a_);cyc=3;break; case 0x86:a=zp();wr(a,x_);cyc=3;break; case 0x88:--y_;setNZ(y_);cyc=2;break; case 0x8a:a_=x_;setNZ(a_);cyc=2;break; case 0x8c:a=abs();wr(a,y_);cyc=4;break; case 0x8d:a=abs();wr(a,a_);cyc=4;break; case 0x8e:a=abs();wr(a,x_);cyc=4;break;
 case 0x90:cyc=2;branch(!(p_&C),cyc);break; case 0x91:a=izy(c);wr(a,a_);cyc=6;break; case 0x94:a=zpx();wr(a,y_);cyc=4;break; case 0x95:a=zpx();wr(a,a_);cyc=4;break; case 0x96:a=zpy();wr(a,x_);cyc=4;break; case 0x98:a_=y_;setNZ(a_);cyc=2;break; case 0x99:a=aby(c);wr(a,a_);cyc=5;break; case 0x9a:s_=x_;cyc=2;break; case 0x9d:a=abx(c);wr(a,a_);cyc=5;break;
 case 0xa0:y_=fetch();setNZ(y_);cyc=2;break; case 0xa1:a=izx();a_=rd(a);setNZ(a_);cyc=6;break; case 0xa2:x_=fetch();setNZ(x_);cyc=2;break; case 0xa4:a=zp();y_=rd(a);setNZ(y_);cyc=3;break; case 0xa5:a=zp();a_=rd(a);setNZ(a_);cyc=3;break; case 0xa6:a=zp();x_=rd(a);setNZ(x_);cyc=3;break; case 0xa8:y_=a_;setNZ(y_);cyc=2;break; case 0xa9:a_=fetch();setNZ(a_);cyc=2;break; case 0xaa:x_=a_;setNZ(x_);cyc=2;break; case 0xac:a=abs();y_=rd(a);setNZ(y_);cyc=4;break; case 0xad:a=abs();a_=rd(a);setNZ(a_);cyc=4;break; case 0xae:a=abs();x_=rd(a);setNZ(x_);cyc=4;break;
 case 0xb0:cyc=2;branch(p_&C,cyc);break; case 0xb1:a=izy(c);a_=rd(a);setNZ(a_);cyc=5+c;break; case 0xb4:a=zpx();y_=rd(a);setNZ(y_);cyc=4;break; case 0xb5:a=zpx();a_=rd(a);setNZ(a_);cyc=4;break; case 0xb6:a=zpy();x_=rd(a);setNZ(x_);cyc=4;break; case 0xb8:setFlag(V,false);cyc=2;break; case 0xb9:a=aby(c);a_=rd(a);setNZ(a_);cyc=4+c;break; case 0xba:x_=s_;setNZ(x_);cyc=2;break; case 0xbc:a=abx(c);y_=rd(a);setNZ(y_);cyc=4+c;break; case 0xbd:a=abx(c);a_=rd(a);setNZ(a_);cyc=4+c;break; case 0xbe:a=aby(c);x_=rd(a);setNZ(x_);cyc=4+c;break;
 case 0xc0:cmp(y_,fetch());cyc=2;break; case 0xc1:a=izx();cmp(a_,rd(a));cyc=6;break; case 0xc4:a=zp();cmp(y_,rd(a));cyc=3;break; case 0xc5:a=zp();cmp(a_,rd(a));cyc=3;break; case 0xc6:a=zp();RMW(--v);cyc=5;break; case 0xc8:++y_;setNZ(y_);cyc=2;break; case 0xc9:cmp(a_,fetch());cyc=2;break; case 0xca:--x_;setNZ(x_);cyc=2;break; case 0xcc:a=abs();cmp(y_,rd(a));cyc=4;break; case 0xcd:a=abs();cmp(a_,rd(a));cyc=4;break; case 0xce:a=abs();RMW(--v);cyc=6;break;
 case 0xd0:cyc=2;branch(!(p_&Z),cyc);break; case 0xd1:a=izy(c);cmp(a_,rd(a));cyc=5+c;break; case 0xd5:a=zpx();cmp(a_,rd(a));cyc=4;break; case 0xd6:a=zpx();RMW(--v);cyc=6;break; case 0xd8:setFlag(D,false);cyc=2;break; case 0xd9:a=aby(c);cmp(a_,rd(a));cyc=4+c;break; case 0xdd:a=abx(c);cmp(a_,rd(a));cyc=4+c;break; case 0xde:a=abx(c);RMW(--v);cyc=7;break;
 case 0xe0:cmp(x_,fetch());cyc=2;break; case 0xe1:a=izx();sbc(rd(a));cyc=6;break; case 0xe4:a=zp();cmp(x_,rd(a));cyc=3;break; case 0xe5:a=zp();sbc(rd(a));cyc=3;break; case 0xe6:a=zp();RMW(++v);cyc=5;break; case 0xe8:++x_;setNZ(x_);cyc=2;break; case 0xe9:case 0xeb:sbc(fetch());cyc=2;break; case 0xea:cyc=2;break; case 0xec:a=abs();cmp(x_,rd(a));cyc=4;break; case 0xed:a=abs();sbc(rd(a));cyc=4;break; case 0xee:a=abs();RMW(++v);cyc=6;break;
 case 0xf0:cyc=2;branch(p_&Z,cyc);break; case 0xf1:a=izy(c);sbc(rd(a));cyc=5+c;break; case 0xf5:a=zpx();sbc(rd(a));cyc=4;break; case 0xf6:a=zpx();RMW(++v);cyc=6;break; case 0xf8:setFlag(D,true);cyc=2;break; case 0xf9:a=aby(c);sbc(rd(a));cyc=4+c;break; case 0xfd:a=abx(c);sbc(rd(a));cyc=4+c;break; case 0xfe:a=abx(c);RMW(++v);cyc=7;break;
 // Common NMOS undocumented NOP encodings. Atari code should not require illegal arithmetic opcodes.
 case 0x04:case 0x44:case 0x64: fetch();cyc=3;break; case 0x0c: fetch16();cyc=4;break; case 0x14:case 0x34:case 0x54:case 0x74:case 0xd4:case 0xf4:fetch();cyc=4;break; case 0x1a:case 0x3a:case 0x5a:case 0x7a:case 0xda:case 0xfa:cyc=2;break; case 0x80:case 0x82:case 0x89:case 0xc2:case 0xe2:fetch();cyc=2;break; case 0x1c:case 0x3c:case 0x5c:case 0x7c:case 0xdc:case 0xfc:a=abx(c);(void)rd(a);cyc=4+c;break;
 default: jammed_=true;cyc=2;break;
 }
#undef RMW
 }
 int wait=bus_->takeWaitCycles();cyc+=wait;cycles_+=u64(cyc);return cyc;}
}
