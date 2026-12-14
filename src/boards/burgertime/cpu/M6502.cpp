// Created by Jacob Hodgkins
#include "M6502.h"
namespace board_burgertime {
M6502::M6502(M6502Bus& b):bus_(b){reset();}
u16 M6502::fetch16(){u8 l=fetch(),h=fetch();return u16(l)|(u16(h)<<8);} 
u16 M6502::zp(){return fetch();} u16 M6502::zpx(){return u8(fetch()+x_);} u16 M6502::zpy(){return u8(fetch()+y_);} u16 M6502::abs(){return fetch16();}
u16 M6502::absx(bool& c){u16 b=fetch16(),a=u16(b+x_);c=(b&0xff00)!=(a&0xff00);return a;} u16 M6502::absy(bool& c){u16 b=fetch16(),a=u16(b+y_);c=(b&0xff00)!=(a&0xff00);return a;}
u16 M6502::indx(){u8 z=u8(fetch()+x_);return u16(rd(z))|(u16(rd(u8(z+1)))<<8);} u16 M6502::indy(bool& c){u8 z=fetch();u16 b=u16(rd(z))|(u16(rd(u8(z+1)))<<8);u16 a=u16(b+y_);c=(b&0xff00)!=(a&0xff00);return a;}
u16 M6502::indirectBug(u16 a){u8 l=rd(a);u16 hiAddr=(a&0xff00)|u8(a+1);return u16(l)|(u16(rd(hiAddr))<<8);} 
void M6502::push(u8 v){wr(u16(0x100|s_),v);--s_;} u8 M6502::pull(){++s_;return rd(u16(0x100|s_));}
void M6502::setNZ(u8 v){setFlag(Z,v==0);setFlag(N,(v&0x80)!=0);} 
void M6502::reset(){a_=x_=y_=0;s_=0xfd;p_=U|I;irqLine_=irqPulse_=nmiPending_=false;cycles_=0;unknown_opcodes_=0;u8 l=rd(0xfffc),h=rd(0xfffd);pc_=u16(l)|(u16(h)<<8);} 
void M6502::adc(u8 v){
    const u8 old=a_; const int carry=flag(C)?1:0;
    const u16 binary=u16(old)+u16(v)+carry;
    const u8 binaryResult=u8(binary);
    if(flag(D)){
        // Original NMOS 6502 decimal ADC flags are not the same as either the
        // final BCD result or a plain binary ADC.  Match the intermediate-ALU
        // behavior used by MAME's NMOS m6502 core, including invalid BCD digits.
        u8 lo=u8((old&0x0f)+(v&0x0f)+carry);
        if(lo>9) lo=u8(lo+6);
        u8 hi=u8((old>>4)+(v>>4)+(lo>15?1:0));
        setFlag(Z,binaryResult==0);
        setFlag(N,(hi&0x08)!=0);
        setFlag(V,((~(old^v)&(old^u8(hi<<4)))&0x80)!=0);
        if(hi>9) hi=u8(hi+6);
        setFlag(C,hi>15);
        a_=u8((u8(hi<<4))|(lo&0x0f));
    }else{
        setFlag(V,((~(old^v)&(old^binaryResult))&0x80)!=0);
        setFlag(C,binary>0xff);a_=binaryResult;setNZ(a_);
    }
}
void M6502::sbc(u8 v){
    if(!flag(D)){adc(u8(~v));return;}
    const u8 old=a_; const int borrow=flag(C)?0:1;
    const int binary=int(old)-int(v)-borrow; const u8 binaryResult=u8(binary);
    setFlag(V,(((old^binaryResult)&(old^v))&0x80)!=0);
    int lo=int(old&0x0f)-int(v&0x0f)-borrow;
    int hi=int(old>>4)-int(v>>4);
    if(lo<0){lo-=6; --hi;} if(hi<0) hi-=6;
    a_=u8(((hi<<4)&0xf0)|(lo&0x0f)); setFlag(C,binary>=0);
    setFlag(Z,binaryResult==0); setFlag(N,(binaryResult&0x80)!=0);
} void M6502::cmp(u8 r,u8 v){u16 t=u16(r)-v;setFlag(C,r>=v);setNZ(u8(t));}
u8 M6502::asl(u8 v){setFlag(C,v&0x80);v<<=1;setNZ(v);return v;} u8 M6502::lsr(u8 v){setFlag(C,v&1);v>>=1;setNZ(v);return v;} u8 M6502::rol(u8 v){bool c=flag(C);setFlag(C,v&0x80);v=u8((v<<1)|(c?1:0));setNZ(v);return v;} u8 M6502::ror(u8 v){bool c=flag(C);setFlag(C,v&1);v=u8((v>>1)|(c?0x80:0));setNZ(v);return v;}
int M6502::interrupt(u16 vector,bool brk){push(u8(pc_>>8));push(u8(pc_));push(u8((p_&~B)|U|(brk?B:0)));setFlag(I,true);u8 l=rd(vector),h=rd(vector+1);pc_=u16(l)|(u16(h)<<8);return 7;}
int M6502::branch(bool cond){s8 d=static_cast<s8>(fetch());if(!cond)return 2;u16 old=pc_;pc_=u16(pc_+d);return ((old&0xff00)!=(pc_&0xff00))?4:3;}
int M6502::step(){
    if(nmiPending_){nmiPending_=false;int c=interrupt(0xfffa,false);cycles_+=c;return c;}
    if((irqLine_||irqPulse_)&&!flag(I)){irqPulse_=false;int c=interrupt(0xfffe,false);cycles_+=c;return c;}
    // HOLD_LINE semantics: a pulsed IRQ remains pending while I is set.
    // It is consumed only when the CPU can actually acknowledge it.
    const u8 o=op(); bool cr=false; u16 ad=0; u8 v=0; int c=2;
#define LOAD(REG,ADDR,CYC) do{ad=(ADDR); REG=rd(ad); setNZ(REG); c=(CYC)+(cr?1:0);}while(0)
#define STORE(REG,ADDR,CYC) do{ad=(ADDR);wr(ad,REG);c=(CYC);}while(0)
#define ALU(FN,ADDR,CYC) do{ad=(ADDR);FN(rd(ad));c=(CYC)+(cr?1:0);}while(0)
#define RMW(FN,ADDR,CYC) do{ad=(ADDR);v=rd(ad);wr(ad,v);v=FN(v);wr(ad,v);c=(CYC);}while(0)
    switch(o){
    case 0x00: ++pc_; c=interrupt(0xfffe,true); break;
    case 0x01: ALU([&](u8 q){a_|=q;setNZ(a_);},indx(),6); break; case 0x05: ALU([&](u8 q){a_|=q;setNZ(a_);},zp(),3); break; case 0x06:RMW([&](u8 q){return asl(q);},zp(),5);break;
    case 0x08:push(p_|B|U);c=3;break; case 0x09:v=fetch();a_|=v;setNZ(a_);c=2;break; case 0x0a:a_=asl(a_);c=2;break; case 0x0d:ALU([&](u8 q){a_|=q;setNZ(a_);},abs(),4);break; case 0x0e:RMW([&](u8 q){return asl(q);},abs(),6);break;
    case 0x10:c=branch(!flag(N));break; case 0x11:ALU([&](u8 q){a_|=q;setNZ(a_);},indy(cr),5);break; case 0x15:ALU([&](u8 q){a_|=q;setNZ(a_);},zpx(),4);break; case 0x16:RMW([&](u8 q){return asl(q);},zpx(),6);break; case 0x18:setFlag(C,false);c=2;break; case 0x19:ALU([&](u8 q){a_|=q;setNZ(a_);},absy(cr),4);break; case 0x1d:ALU([&](u8 q){a_|=q;setNZ(a_);},absx(cr),4);break; case 0x1e:ad=absx(cr);RMW([&](u8 q){return asl(q);},ad,7);break;
    case 0x20:ad=fetch16();{u16 r=pc_-1;push(u8(r>>8));push(u8(r));pc_=ad;}c=6;break; case 0x21:ALU([&](u8 q){a_&=q;setNZ(a_);},indx(),6);break; case 0x24:ad=zp();v=rd(ad);setFlag(Z,(a_&v)==0);setFlag(N,v&0x80);setFlag(V,v&0x40);c=3;break; case 0x25:ALU([&](u8 q){a_&=q;setNZ(a_);},zp(),3);break; case 0x26:RMW([&](u8 q){return rol(q);},zp(),5);break; case 0x28:p_=(pull()&~B)|U;c=4;break; case 0x29:a_&=fetch();setNZ(a_);c=2;break; case 0x2a:a_=rol(a_);c=2;break; case 0x2c:ad=abs();v=rd(ad);setFlag(Z,(a_&v)==0);setFlag(N,v&0x80);setFlag(V,v&0x40);c=4;break; case 0x2d:ALU([&](u8 q){a_&=q;setNZ(a_);},abs(),4);break; case 0x2e:RMW([&](u8 q){return rol(q);},abs(),6);break;
    case 0x30:c=branch(flag(N));break; case 0x31:ALU([&](u8 q){a_&=q;setNZ(a_);},indy(cr),5);break; case 0x35:ALU([&](u8 q){a_&=q;setNZ(a_);},zpx(),4);break; case 0x36:RMW([&](u8 q){return rol(q);},zpx(),6);break; case 0x38:setFlag(C,true);c=2;break; case 0x39:ALU([&](u8 q){a_&=q;setNZ(a_);},absy(cr),4);break; case 0x3d:ALU([&](u8 q){a_&=q;setNZ(a_);},absx(cr),4);break; case 0x3e:ad=absx(cr);RMW([&](u8 q){return rol(q);},ad,7);break;
    case 0x40:p_=(pull()&~B)|U;{u8 l=pull(),h=pull();pc_=u16(l)|(u16(h)<<8);}c=6;break; case 0x41:ALU([&](u8 q){a_^=q;setNZ(a_);},indx(),6);break; case 0x45:ALU([&](u8 q){a_^=q;setNZ(a_);},zp(),3);break; case 0x46:RMW([&](u8 q){return lsr(q);},zp(),5);break; case 0x48:push(a_);c=3;break; case 0x49:a_^=fetch();setNZ(a_);c=2;break; case 0x4a:a_=lsr(a_);c=2;break; case 0x4c:pc_=abs();c=3;break; case 0x4d:ALU([&](u8 q){a_^=q;setNZ(a_);},abs(),4);break; case 0x4e:RMW([&](u8 q){return lsr(q);},abs(),6);break;
    case 0x50:c=branch(!flag(V));break; case 0x51:ALU([&](u8 q){a_^=q;setNZ(a_);},indy(cr),5);break; case 0x55:ALU([&](u8 q){a_^=q;setNZ(a_);},zpx(),4);break; case 0x56:RMW([&](u8 q){return lsr(q);},zpx(),6);break; case 0x58:setFlag(I,false);c=2;break; case 0x59:ALU([&](u8 q){a_^=q;setNZ(a_);},absy(cr),4);break; case 0x5d:ALU([&](u8 q){a_^=q;setNZ(a_);},absx(cr),4);break; case 0x5e:ad=absx(cr);RMW([&](u8 q){return lsr(q);},ad,7);break;
    case 0x60:{u8 l=pull(),h=pull();pc_=u16((u16(l)|(u16(h)<<8))+1);}c=6;break; case 0x61:ALU([&](u8 q){adc(q);},indx(),6);break; case 0x65:ALU([&](u8 q){adc(q);},zp(),3);break; case 0x66:RMW([&](u8 q){return ror(q);},zp(),5);break; case 0x68:a_=pull();setNZ(a_);c=4;break; case 0x69:adc(fetch());c=2;break; case 0x6a:a_=ror(a_);c=2;break; case 0x6c:pc_=indirectBug(abs());c=5;break; case 0x6d:ALU([&](u8 q){adc(q);},abs(),4);break; case 0x6e:RMW([&](u8 q){return ror(q);},abs(),6);break;
    case 0x70:c=branch(flag(V));break; case 0x71:ALU([&](u8 q){adc(q);},indy(cr),5);break; case 0x75:ALU([&](u8 q){adc(q);},zpx(),4);break; case 0x76:RMW([&](u8 q){return ror(q);},zpx(),6);break; case 0x78:setFlag(I,true);c=2;break; case 0x79:ALU([&](u8 q){adc(q);},absy(cr),4);break; case 0x7d:ALU([&](u8 q){adc(q);},absx(cr),4);break; case 0x7e:ad=absx(cr);RMW([&](u8 q){return ror(q);},ad,7);break;
    case 0x81:STORE(a_,indx(),6);break; case 0x84:STORE(y_,zp(),3);break; case 0x85:STORE(a_,zp(),3);break; case 0x86:STORE(x_,zp(),3);break; case 0x88:--y_;setNZ(y_);c=2;break; case 0x8a:a_=x_;setNZ(a_);c=2;break; case 0x8c:STORE(y_,abs(),4);break; case 0x8d:STORE(a_,abs(),4);break; case 0x8e:STORE(x_,abs(),4);break;
    case 0x90:c=branch(!flag(C));break; case 0x91:ad=indy(cr);STORE(a_,ad,6);break; case 0x94:STORE(y_,zpx(),4);break; case 0x95:STORE(a_,zpx(),4);break; case 0x96:STORE(x_,zpy(),4);break; case 0x98:a_=y_;setNZ(a_);c=2;break; case 0x99:ad=absy(cr);STORE(a_,ad,5);break; case 0x9a:s_=x_;c=2;break; case 0x9d:ad=absx(cr);STORE(a_,ad,5);break;
    case 0xa0:y_=fetch();setNZ(y_);c=2;break; case 0xa1:LOAD(a_,indx(),6);break; case 0xa2:x_=fetch();setNZ(x_);c=2;break; case 0xa4:LOAD(y_,zp(),3);break; case 0xa5:LOAD(a_,zp(),3);break; case 0xa6:LOAD(x_,zp(),3);break; case 0xa8:y_=a_;setNZ(y_);c=2;break; case 0xa9:a_=fetch();setNZ(a_);c=2;break; case 0xaa:x_=a_;setNZ(x_);c=2;break; case 0xac:LOAD(y_,abs(),4);break; case 0xad:LOAD(a_,abs(),4);break; case 0xae:LOAD(x_,abs(),4);break;
    case 0xb0:c=branch(flag(C));break; case 0xb1:LOAD(a_,indy(cr),5);break; case 0xb4:LOAD(y_,zpx(),4);break; case 0xb5:LOAD(a_,zpx(),4);break; case 0xb6:LOAD(x_,zpy(),4);break; case 0xb8:setFlag(V,false);c=2;break; case 0xb9:LOAD(a_,absy(cr),4);break; case 0xba:x_=s_;setNZ(x_);c=2;break; case 0xbc:LOAD(y_,absx(cr),4);break; case 0xbd:LOAD(a_,absx(cr),4);break; case 0xbe:LOAD(x_,absy(cr),4);break;
    case 0xc0:cmp(y_,fetch());c=2;break; case 0xc1:ALU([&](u8 q){cmp(a_,q);},indx(),6);break; case 0xc4:ALU([&](u8 q){cmp(y_,q);},zp(),3);break; case 0xc5:ALU([&](u8 q){cmp(a_,q);},zp(),3);break; case 0xc6:RMW([&](u8 q){--q;setNZ(q);return q;},zp(),5);break; case 0xc8:++y_;setNZ(y_);c=2;break; case 0xc9:cmp(a_,fetch());c=2;break; case 0xca:--x_;setNZ(x_);c=2;break; case 0xcc:ALU([&](u8 q){cmp(y_,q);},abs(),4);break; case 0xcd:ALU([&](u8 q){cmp(a_,q);},abs(),4);break; case 0xce:RMW([&](u8 q){--q;setNZ(q);return q;},abs(),6);break;
    case 0xd0:c=branch(!flag(Z));break; case 0xd1:ALU([&](u8 q){cmp(a_,q);},indy(cr),5);break; case 0xd5:ALU([&](u8 q){cmp(a_,q);},zpx(),4);break; case 0xd6:RMW([&](u8 q){--q;setNZ(q);return q;},zpx(),6);break; case 0xd8:setFlag(D,false);c=2;break; case 0xd9:ALU([&](u8 q){cmp(a_,q);},absy(cr),4);break; case 0xdd:ALU([&](u8 q){cmp(a_,q);},absx(cr),4);break; case 0xde:ad=absx(cr);RMW([&](u8 q){--q;setNZ(q);return q;},ad,7);break;
    case 0xe0:cmp(x_,fetch());c=2;break; case 0xe1:ALU([&](u8 q){sbc(q);},indx(),6);break; case 0xe4:ALU([&](u8 q){cmp(x_,q);},zp(),3);break; case 0xe5:ALU([&](u8 q){sbc(q);},zp(),3);break; case 0xe6:RMW([&](u8 q){++q;setNZ(q);return q;},zp(),5);break; case 0xe8:++x_;setNZ(x_);c=2;break; case 0xe9:case 0xeb:sbc(fetch());c=2;break; case 0xea:c=2;break; case 0xec:ALU([&](u8 q){cmp(x_,q);},abs(),4);break; case 0xed:ALU([&](u8 q){sbc(q);},abs(),4);break; case 0xee:RMW([&](u8 q){++q;setNZ(q);return q;},abs(),6);break;
    case 0xf0:c=branch(flag(Z));break; case 0xf1:ALU([&](u8 q){sbc(q);},indy(cr),5);break; case 0xf5:ALU([&](u8 q){sbc(q);},zpx(),4);break; case 0xf6:RMW([&](u8 q){++q;setNZ(q);return q;},zpx(),6);break; case 0xf8:setFlag(D,true);c=2;break; case 0xf9:ALU([&](u8 q){sbc(q);},absy(cr),4);break; case 0xfd:ALU([&](u8 q){sbc(q);},absx(cr),4);break; case 0xfe:ad=absx(cr);RMW([&](u8 q){++q;setNZ(q);return q;},ad,7);break;
    // Common NMOS undocumented NOPs. They are harmless and retain operand length/cycle shape.
    case 0x04:case 0x44:case 0x64: fetch();c=3;break; case 0x0c:fetch16();c=4;break;
    case 0x14:case 0x34:case 0x54:case 0x74:case 0xd4:case 0xf4:fetch();c=4;break;
    case 0x1a:case 0x3a:case 0x5a:case 0x7a:case 0xda:case 0xfa:c=2;break;
    case 0x80:case 0x82:case 0x89:case 0xc2:case 0xe2:fetch();c=2;break;
    case 0x1c:case 0x3c:case 0x5c:case 0x7c:case 0xdc:case 0xfc:ad=absx(cr);(void)rd(ad);c=4+(cr?1:0);break;
    default: ++unknown_opcodes_; c=2; break;
    }
#undef LOAD
#undef STORE
#undef ALU
#undef RMW
    p_|=U; cycles_+=c; return c;
}
}
