#include "Intel8080.h"
#include <array>
#include <cstring>
namespace invemu {
namespace {
std::array<u8,256> makeSzpTable(){
    std::array<u8,256> t={{0}};
    for(unsigned i=0;i<256;++i){
        u8 f=0x02; // PSW bit 1 reads as one on the 8080.
        if(i==0) f|=0x40;
        if(i&0x80) f|=0x80;
        unsigned x=i,ones=0; while(x){ones+=x&1u;x>>=1;}
        if((ones&1u)==0) f|=0x04;
        t[i]=f;
    }
    return t;
}
const std::array<u8,256> kSzpTable=makeSzpTable();
}

Intel8080::Intel8080(Intel8080Bus& b):bus_(b){reset();}
void Intel8080::normalizeFlags(){ r_.f=(r_.f & (SF|ZF|AF|PF|CF))|FIXED; }
void Intel8080::reset(){ std::memset(&r_,0,sizeof(r_)); r_.f=FIXED; interrupt_enable_=false; halted_=false; interrupt_pending_=false; pending_opcode_=0; last_opcode_=0; ei_delay_=0; }
u8 Intel8080::szp(u8 v) const { return kSzpTable[v]; }
#ifdef INVEMU_TESTING
void Intel8080::setRegistersForTesting(const Intel8080Registers& regs){ r_=regs; normalizeFlags(); halted_=false; interrupt_pending_=false; interrupt_enable_=false; ei_delay_=0; }
#endif
u16 Intel8080::rp(int c) const { switch(c&3){case 0:return (u16(r_.b)<<8)|r_.c; case 1:return (u16(r_.d)<<8)|r_.e; case 2:return (u16(r_.h)<<8)|r_.l; default:return r_.sp;} }
void Intel8080::setrp(int c,u16 v){ switch(c&3){case 0:r_.b=v>>8;r_.c=v;break;case 1:r_.d=v>>8;r_.e=v;break;case 2:r_.h=v>>8;r_.l=v;break;default:r_.sp=v;break;} }
u8 Intel8080::rb(int c){ switch(c&7){case 0:return r_.b;case 1:return r_.c;case 2:return r_.d;case 3:return r_.e;case 4:return r_.h;case 5:return r_.l;case 6:return bus_.readMemory((u16(r_.h)<<8)|r_.l);default:return r_.a;} }
void Intel8080::wb(int c,u8 v){ switch(c&7){case 0:r_.b=v;break;case 1:r_.c=v;break;case 2:r_.d=v;break;case 3:r_.e=v;break;case 4:r_.h=v;break;case 5:r_.l=v;break;case 6:bus_.writeMemory((u16(r_.h)<<8)|r_.l,v);break;default:r_.a=v;break;} }
u8 Intel8080::fetch8(){ return bus_.readMemory(r_.pc++); }
u16 Intel8080::fetch16(){ u8 lo=fetch8(),hi=fetch8(); return u16(lo)|(u16(hi)<<8); }
void Intel8080::push(u16 v){ bus_.writeMemory(--r_.sp,u8(v>>8)); bus_.writeMemory(--r_.sp,u8(v)); }
u16 Intel8080::pop(){ u8 lo=bus_.readMemory(r_.sp++),hi=bus_.readMemory(r_.sp++); return u16(lo)|(u16(hi)<<8); }
u8 Intel8080::inr(u8 v){ u8 n=u8(v+1); u8 keep=r_.f&CF; r_.f=keep|szp(n); if((v&0x0f)==0x0f)r_.f|=AF; return n; }
u8 Intel8080::dcr(u8 v){ u8 n=u8(v-1); u8 keep=r_.f&CF; r_.f=keep|szp(n); if((v&0x0f)!=0x00)r_.f|=AF; return n; }
void Intel8080::add(u8 v,bool wc){ unsigned c=wc&& (r_.f&CF)?1:0; unsigned a=r_.a; unsigned z=a+v+c; r_.f=szp(u8(z)); if(((a&15)+(v&15)+c)>15)r_.f|=AF; if(z>255)r_.f|=CF; r_.a=u8(z); }
void Intel8080::sub(u8 v,bool wborr,bool store){ const int b=wborr&&(r_.f&CF)?1:0; const int a=r_.a; const int q=a-int(v)-b; const u8 z=u8(q); r_.f=szp(z); if(q<0)r_.f|=CF; if((~(a^q^int(v))&AF)!=0)r_.f|=AF; if(store)r_.a=z; }
void Intel8080::ana(u8 v){ const u8 old=r_.a; const u8 hc=u8(((old|v)<<1)&AF); r_.a&=v; r_.f=szp(r_.a)|hc; }
void Intel8080::xra(u8 v){ r_.a^=v; r_.f=szp(r_.a); }
void Intel8080::ora(u8 v){ r_.a|=v; r_.f=szp(r_.a); }
void Intel8080::cmp(u8 v){ sub(v,false,false); }
void Intel8080::daa(){
    // 8080 DAA is not just a generic BCD correction: carry is preserved from
    // the incoming PSW, a new carry is generated when the original A > 0x99,
    // and auxiliary carry is the bit-4 transition caused by the adjustment.
    // This mirrors the hardware-oriented reference behavior even for invalid
    // packed-BCD inputs, which are useful CPU conformance edge cases.
    const u8 old_a=r_.a;
    unsigned adjusted=old_a;
    if((r_.f&AF)!=0 || (old_a&0x0f)>9) adjusted+=0x06;
    if((r_.f&CF)!=0 || old_a>0x99) adjusted+=0x60;
    const u8 new_a=u8(adjusted);
    const u8 carry=u8((r_.f&CF) | (old_a>0x99?CF:0));
    const u8 aux=u8((old_a^new_a)&AF);
    r_.a=new_a;
    r_.f=u8(szp(new_a)|carry|aux);
}
void Intel8080::dad(u16 v){ unsigned long z=(unsigned long)rp(2)+v; setrp(2,u16(z)); r_.f=(r_.f&~CF)|(z>0xffff?CF:0); normalizeFlags(); }
bool Intel8080::condition(int c) const { switch(c&7){case 0:return !(r_.f&ZF);case 1:return r_.f&ZF;case 2:return !(r_.f&CF);case 3:return r_.f&CF;case 4:return !(r_.f&PF);case 5:return r_.f&PF;case 6:return !(r_.f&SF);default:return r_.f&SF;} }
int Intel8080::doCall(bool t){ u16 a=fetch16(); if(t){push(r_.pc);r_.pc=a;return 17;} return 11; }
int Intel8080::doRet(bool t){ if(t){r_.pc=pop();return 11;} return 5; }
void Intel8080::rst(int n){ push(r_.pc); r_.pc=u16((n&7)*8); }
void Intel8080::requestInterrupt(u8 op){ if(interrupt_enable_ && ei_delay_==0 && !interrupt_pending_){ interrupt_pending_=true; pending_opcode_=op; } }
int Intel8080::step(){
    if(interrupt_pending_ && interrupt_enable_ && ei_delay_==0){ interrupt_pending_=false; interrupt_enable_=false; halted_=false; int n=(pending_opcode_>>3)&7; rst(n); last_opcode_=pending_opcode_; return 11; }
    if(halted_) return 4;
    u8 op=fetch8(); last_opcode_=op; int cycles=4;
    if((op&0xc0)==0x40){ if(op==0x76){halted_=true;cycles=7;} else {int d=(op>>3)&7,s=op&7; wb(d,rb(s)); cycles=(d==6||s==6)?7:5;} }
    else if((op&0xc0)==0x80){ u8 v=rb(op&7); int alu=(op>>3)&7; switch(alu){case 0:add(v,false);break;case 1:add(v,true);break;case 2:sub(v,false,true);break;case 3:sub(v,true,true);break;case 4:ana(v);break;case 5:xra(v);break;case 6:ora(v);break;case 7:cmp(v);break;} cycles=((op&7)==6)?7:4; }
    else if((op&0xc7)==0x04){ int d=(op>>3)&7; wb(d,inr(rb(d))); cycles=d==6?10:5; }
    else if((op&0xc7)==0x05){ int d=(op>>3)&7; wb(d,dcr(rb(d))); cycles=d==6?10:5; }
    else if((op&0xc7)==0x06){ int d=(op>>3)&7; wb(d,fetch8()); cycles=d==6?10:7; }
    else if((op&0xcf)==0x01){ setrp((op>>4)&3,fetch16()); cycles=10; }
    else if((op&0xcf)==0x03){ int p=(op>>4)&3; setrp(p,u16(rp(p)+1)); cycles=5; }
    else if((op&0xcf)==0x0b){ int p=(op>>4)&3; setrp(p,u16(rp(p)-1)); cycles=5; }
    else if((op&0xcf)==0x09){ dad(rp((op>>4)&3)); cycles=10; }
    else if((op&0xc7)==0xc0){ cycles=doRet(condition((op>>3)&7)); }
    else if((op&0xc7)==0xc2){ u16 a=fetch16(); if(condition((op>>3)&7))r_.pc=a; cycles=10; }
    else if((op&0xc7)==0xc4){ cycles=doCall(condition((op>>3)&7)); }
    else if((op&0xc7)==0xc7){ rst((op>>3)&7); cycles=11; }
    else if((op&0xcf)==0xc1){ int p=(op>>4)&3; u16 v=pop(); if(p==3){r_.a=u8(v>>8);r_.f=u8(v);normalizeFlags();}else setrp(p,v); cycles=10; }
    else if((op&0xcf)==0xc5){ int p=(op>>4)&3; u16 v=(p==3)?u16((u16(r_.a)<<8)|((r_.f&0xd5)|FIXED)):rp(p); push(v); cycles=11; }
    else {
      switch(op){
        case 0x00:case 0x08:case 0x10:case 0x18:case 0x20:case 0x28:case 0x30:case 0x38: cycles=4;break;
        case 0x02:bus_.writeMemory(rp(0),r_.a);cycles=7;break; case 0x0a:r_.a=bus_.readMemory(rp(0));cycles=7;break;
        case 0x12:bus_.writeMemory(rp(1),r_.a);cycles=7;break; case 0x1a:r_.a=bus_.readMemory(rp(1));cycles=7;break;
        case 0x07:{u8 c=r_.a>>7;r_.a=u8((r_.a<<1)|c);r_.f=(r_.f&~CF)|(c?CF:0);normalizeFlags();cycles=4;break;}
        case 0x0f:{u8 c=r_.a&1;r_.a=u8((r_.a>>1)|(c<<7));r_.f=(r_.f&~CF)|(c?CF:0);normalizeFlags();cycles=4;break;}
        case 0x17:{u8 old=(r_.f&CF)?1:0,c=r_.a>>7;r_.a=u8((r_.a<<1)|old);r_.f=(r_.f&~CF)|(c?CF:0);normalizeFlags();cycles=4;break;}
        case 0x1f:{u8 old=(r_.f&CF)?0x80:0,c=r_.a&1;r_.a=u8((r_.a>>1)|old);r_.f=(r_.f&~CF)|(c?CF:0);normalizeFlags();cycles=4;break;}
        case 0x22:{u16 a=fetch16();bus_.writeMemory(a,r_.l);bus_.writeMemory(u16(a+1),r_.h);cycles=16;break;}
        case 0x2a:{u16 a=fetch16();r_.l=bus_.readMemory(a);r_.h=bus_.readMemory(u16(a+1));cycles=16;break;}
        case 0x27:daa();cycles=4;break; case 0x2f:r_.a=~r_.a;cycles=4;break;
        case 0x32:{u16 a=fetch16();bus_.writeMemory(a,r_.a);cycles=13;break;} case 0x3a:{u16 a=fetch16();r_.a=bus_.readMemory(a);cycles=13;break;}
        case 0x37:r_.f|=CF;normalizeFlags();cycles=4;break; case 0x3f:r_.f^=CF;normalizeFlags();cycles=4;break;
        case 0xc3:case 0xcb:r_.pc=fetch16();cycles=10;break; case 0xc9:case 0xd9:r_.pc=pop();cycles=10;break;
        case 0xcd:case 0xdd:case 0xed:case 0xfd:cycles=doCall(true);break;
        case 0xc6:add(fetch8(),false);cycles=7;break; case 0xce:add(fetch8(),true);cycles=7;break;
        case 0xd6:sub(fetch8(),false,true);cycles=7;break; case 0xde:sub(fetch8(),true,true);cycles=7;break;
        case 0xe6:ana(fetch8());cycles=7;break; case 0xee:xra(fetch8());cycles=7;break; case 0xf6:ora(fetch8());cycles=7;break; case 0xfe:cmp(fetch8());cycles=7;break;
        case 0xd3:{u8 p=fetch8();bus_.writePort(p,r_.a);cycles=10;break;} case 0xdb:{u8 p=fetch8();r_.a=bus_.readPort(p);cycles=10;break;}
        case 0xe3:{u8 lo=bus_.readMemory(r_.sp),hi=bus_.readMemory(u16(r_.sp+1));bus_.writeMemory(r_.sp,r_.l);bus_.writeMemory(u16(r_.sp+1),r_.h);r_.l=lo;r_.h=hi;cycles=18;break;}
        case 0xe9:r_.pc=rp(2);cycles=5;break; case 0xeb:{u8 th=r_.h,tl=r_.l;r_.h=r_.d;r_.l=r_.e;r_.d=th;r_.e=tl;cycles=4;break;}
        case 0xf3:interrupt_enable_=false;ei_delay_=0;interrupt_pending_=false;cycles=4;break;
        case 0xf9:r_.sp=rp(2);cycles=5;break;
        case 0xfb:ei_delay_=2;cycles=4;break;
        default: cycles=4;break;
      }
    }
    normalizeFlags();
    if(ei_delay_>0){ --ei_delay_; if(ei_delay_==0) interrupt_enable_=true; }
    return cycles;
}
}
