#include "M6809.h"
namespace board_qix {
M6809::M6809():a_(0),b_(0),dp_(0),cc_(I|F),x_(0),y_(0),u_(0),s_(0),pc_(0),cycles_(0),unsupported_opcodes_(0),irq_(false),firq_(false),nmi_pending_(false),sync_wait_(false),cwai_wait_(false){}
void M6809::connect(Read r, Write w){ rd_=r; wr_=w; }
void M6809::reset(){ a_=b_=dp_=0; x_=y_=u_=s_=0; cc_=I|F; irq_=firq_=nmi_pending_=false; sync_wait_=cwai_wait_=false; pc_=r16(0xfffe); cycles_=0; unsupported_opcodes_=0; }
void M6809::setNZ8(u8 v){ cc_&=~(N|Z); if(v&0x80)cc_|=N; if(!v)cc_|=Z; }
void M6809::setNZ16(u16 v){ cc_&=~(N|Z); if(v&0x8000)cc_|=N; if(!v)cc_|=Z; }
u8 M6809::add8(u8 p,u8 q,bool cin){ unsigned c=cin&& (cc_&C); unsigned r=unsigned(p)+q+c; cc_&=~(H|N|Z|V|C); if(((p&15)+(q&15)+c)&0x10)cc_|=H; u8 v=u8(r); if(v&0x80)cc_|=N; if(!v)cc_|=Z; if((~(p^q)&(p^v)&0x80))cc_|=V; if(r&0x100)cc_|=C; return v; }
u8 M6809::sub8(u8 p,u8 q,bool cin){ unsigned c=cin&&(cc_&C); unsigned r=unsigned(p)-q-c; u8 v=u8(r); cc_&=~(N|Z|V|C); if(v&0x80)cc_|=N; if(!v)cc_|=Z; if(((p^q)&(p^v)&0x80))cc_|=V; if(r&0x100)cc_|=C; return v; }
u16 M6809::add16(u16 p,u16 q){ unsigned r=unsigned(p)+q; u16 v=u16(r); cc_&=~(N|Z|V|C); if(v&0x8000)cc_|=N; if(!v)cc_|=Z; if((~(p^q)&(p^v)&0x8000))cc_|=V; if(r&0x10000)cc_|=C; return v; }
u16 M6809::sub16(u16 p,u16 q){ unsigned r=unsigned(p)-q; u16 v=u16(r); cc_&=~(N|Z|V|C); if(v&0x8000)cc_|=N; if(!v)cc_|=Z; if(((p^q)&(p^v)&0x8000))cc_|=V; if(r&0x10000)cc_|=C; return v; }
u8 M6809::neg8(u8 v){ unsigned r=0-v; u8 o=u8(r); cc_&=~(N|Z|V|C); if(o&0x80)cc_|=N; if(!o)cc_|=Z; if(v==0x80)cc_|=V; if(v)cc_|=C; return o; }
u8 M6809::inc8(u8 v){u8 o=u8(v+1); cc_&=~(N|Z|V); if(o&0x80)cc_|=N;if(!o)cc_|=Z;if(v==0x7f)cc_|=V;return o;}
u8 M6809::dec8(u8 v){u8 o=u8(v-1); cc_&=~(N|Z|V);if(o&0x80)cc_|=N;if(!o)cc_|=Z;if(v==0x80)cc_|=V;return o;}
u8 M6809::asl8(u8 v){u8 o=u8(v<<1);cc_&=~(N|Z|V|C);if(v&0x80)cc_|=C;if(o&0x80)cc_|=N;if(!o)cc_|=Z;if(bool(cc_&N)!=bool(cc_&C))cc_|=V;return o;}
u8 M6809::lsr8(u8 v){u8 o=v>>1;cc_&=~(N|Z|C);if(v&1)cc_|=C;if(!o)cc_|=Z;return o;}
u8 M6809::asr8(u8 v){u8 o=(v>>1)|(v&0x80);cc_&=~(N|Z|C);if(v&1)cc_|=C;if(o&0x80)cc_|=N;if(!o)cc_|=Z;return o;}
u8 M6809::rol8(u8 v){u8 c=cc_&C?1:0;u8 o=u8((v<<1)|c);cc_&=~(N|Z|V|C);if(v&0x80)cc_|=C;if(o&0x80)cc_|=N;if(!o)cc_|=Z;if(bool(cc_&N)!=bool(cc_&C))cc_|=V;return o;}
u8 M6809::ror8(u8 v){u8 c=cc_&C?0x80:0;u8 o=(v>>1)|c;cc_&=~(N|Z|C);if(v&1)cc_|=C;if(o&0x80)cc_|=N;if(!o)cc_|=Z;return o;}
bool M6809::cond(int n)const{bool c=cc_&C,z=cc_&Z,v=cc_&V,nn=cc_&N;switch(n&15){case 0:return true;case 1:return false;case 2:return !(c||z);case 3:return c||z;case 4:return !c;case 5:return c;case 6:return !z;case 7:return z;case 8:return !v;case 9:return v;case 10:return !nn;case 11:return nn;case 12:return nn==v;case 13:return nn!=v;case 14:return !z&&(nn==v);default:return z||(nn!=v);}}
u16 M6809::direct(){return (u16(dp_)<<8)|fetch8();} u16 M6809::extended(){return fetch16();}
u16& M6809::idxReg(int c){switch(c&3){default:case 0:return x_;case 1:return y_;case 2:return u_;case 3:return s_;}}
u16 M6809::indexed(int& extra){u8 p=fetch8();extra=0;if(!(p&0x80)){int off=p&0x1f;if(off&0x10)off-=32;extra=1;return u16(idxReg((p>>5)&3)+off);}u16 &r=idxReg((p>>5)&3);u16 ea=0;bool ind=p&0x10;switch(p&0x0f){case 0:ea=r;r++;extra=2;break;case 1:ea=r;r+=2;extra=3;break;case 2:r--;ea=r;extra=2;break;case 3:r-=2;ea=r;extra=3;break;case 4:ea=r;break;case 5:ea=u16(r+s8(b_));extra=1;break;case 6:ea=u16(r+s8(a_));extra=1;break;case 8:ea=u16(r+s8(fetch8()));extra=1;break;case 9:ea=u16(r+s16(fetch16()));extra=4;break;case 11:ea=u16(r+s16((u16(a_)<<8)|b_));extra=4;break;case 12:{s8 o=s8(fetch8());ea=u16(pc_+o);extra=1;}break;case 13:{s16 o=s16(fetch16());ea=u16(pc_+o);extra=5;}break;case 15:ea=fetch16();extra=5;break;default:ea=r;break;}if(ind){ea=r16(ea);extra+=3;}return ea;}
int M6809::unaryMem(u8 op,u16 ea){if((op&15)==14){pc_=ea;return 0;}u8 v=r8(ea);switch(op&15){case 0:v=neg8(v);w8(ea,v);break;case 3:v=~v;cc_&=~(N|Z|V);cc_|=C;setNZ8(v);w8(ea,v);break;case 4:v=lsr8(v);w8(ea,v);break;case 6:v=ror8(v);w8(ea,v);break;case 7:v=asr8(v);w8(ea,v);break;case 8:v=asl8(v);w8(ea,v);break;case 9:v=rol8(v);w8(ea,v);break;case 10:v=dec8(v);w8(ea,v);break;case 12:v=inc8(v);w8(ea,v);break;case 13:cc_&=~(N|Z|V);setNZ8(v);break;case 15:cc_&=~(N|Z|V|C);cc_|=Z;w8(ea,0);break;default:++unsupported_opcodes_;break;}return 0;}
int M6809::unaryReg(u8 op,u8& r){switch(op&15){case 0:r=neg8(r);break;case 3:r=~r;cc_&=~(N|Z|V);cc_|=C;setNZ8(r);break;case 4:r=lsr8(r);break;case 6:r=ror8(r);break;case 7:r=asr8(r);break;case 8:r=asl8(r);break;case 9:r=rol8(r);break;case 10:r=dec8(r);break;case 12:r=inc8(r);break;case 13:cc_&=~(N|Z|V);setNZ8(r);break;case 15:cc_&=~(N|Z|V|C);cc_|=Z;r=0;break;default:++unsupported_opcodes_;break;}return 0;}
u16 M6809::getReg16(int c)const{switch(c){case 0:return (u16(a_)<<8)|b_;case 1:return x_;case 2:return y_;case 3:return u_;case 4:return s_;case 5:return pc_;default:return 0xffff;}}
u8 M6809::getReg8(int c)const{switch(c){case 8:return a_;case 9:return b_;case 10:return cc_;case 11:return dp_;default:return 0xff;}}
void M6809::setReg16(int c,u16 v){switch(c){case 0:a_=v>>8;b_=v;break;case 1:x_=v;break;case 2:y_=v;break;case 3:u_=v;break;case 4:s_=v;break;case 5:pc_=v;break;}}
void M6809::setReg8(int c,u8 v){switch(c){case 8:a_=v;break;case 9:b_=v;break;case 10:cc_=v;break;case 11:dp_=v;break;}}
void M6809::fullStack(u16& sp){cc_|=E;push16(sp,pc_);push16(sp,u_);push16(sp,y_);push16(sp,x_);push8(sp,dp_);push8(sp,b_);push8(sp,a_);push8(sp,cc_);}
void M6809::interruptFull(u16 vec){fullStack(s_);cc_|=I;pc_=r16(vec);}
void M6809::interruptFast(){cc_&=~E;push16(s_,pc_);push8(s_,cc_);cc_|=I|F;pc_=r16(0xfff6);}
int M6809::execPage(u8 page,u8 op){
    // SWI2/SWI3 stack the complete state but, unlike SWI, do not mask IRQ/FIRQ.
    if(op==0x3f){
        fullStack(s_);
        pc_=r16(page==0x10?0xfff4:0xfff2);
        return 20;
    }
    if(page==0x10 && op>=0x20&&op<=0x2f){
        const s16 d=s16(fetch16());
        const bool take=cond(op&15);
        if(take)pc_=u16(pc_+d);
        return take?6:5;
    }
    int mode=(op>>4)&3;
    int lo=op&15;
    if(op<0x80)return 1;
    u16 ea=0,val=0;
    int ex=0;
    const bool imm=(mode==0);
    auto get16=[&](){
        if(imm)return fetch16();
        if(mode==1)ea=direct();
        else if(mode==2)ea=indexed(ex);
        else ea=extended();
        return r16(ea);
    };
    auto cmpCycles=[&](){return mode==0?5:(mode==1?7:(mode==2?7+ex:8));};
    auto loadCycles=[&](){return mode==0?4:(mode==1?6:(mode==2?6+ex:7));};
    auto storeCycles=[&](){return mode==1?6:(mode==2?6+ex:7);};

    if(page==0x10){
      if(lo==3 && op<0xC0){val=get16();u16 d=(u16(a_)<<8)|b_;sub16(d,val);return cmpCycles();}
      if(lo==0xC && op<0xC0){val=get16();sub16(y_,val);return cmpCycles();}
      if(lo==0xE && op<0xC0){val=get16();y_=val;setNZ16(y_);cc_&=~V;return loadCycles();}
      if(lo==0xF && !imm && op<0xC0){
          if(mode==1)ea=direct();else if(mode==2)ea=indexed(ex);else ea=extended();
          w8(ea,y_>>8);w8(u16(ea+1),u8(y_));setNZ16(y_);cc_&=~V;return storeCycles();
      }
      if((op&0xCF)==0xCE){val=get16();s_=val;setNZ16(s_);cc_&=~V;return loadCycles();}
      if(lo==0xF && (op&0xC0)==0xC0 && !imm){
          if(mode==1)ea=direct();else if(mode==2)ea=indexed(ex);else ea=extended();
          w8(ea,s_>>8);w8(u16(ea+1),u8(s_));setNZ16(s_);cc_&=~V;return storeCycles();
      }
    } else {
      if(lo==3 && op<0xC0){val=get16();sub16(u_,val);return cmpCycles();}
      if(lo==0xC && op<0xC0){val=get16();sub16(s_,val);return cmpCycles();}
    }
    ++unsupported_opcodes_;
    return 1;
}
int M6809::step(){
    // CWAI has already stacked the entire machine state.  When an enabled
    // interrupt arrives, only interrupt-mask updates and vector fetch remain.
    if(cwai_wait_){
        u16 vec=0;
        if(nmi_pending_){nmi_pending_=false;vec=0xfffc;cc_|=I|F;}
        else if(firq_ && !(cc_&F)){vec=0xfff6;cc_|=I|F;}
        else if(irq_ && !(cc_&I)){vec=0xfff8;cc_|=I;}
        if(vec){cwai_wait_=false;pc_=r16(vec);cycles_+=4;return 4;}
        cycles_++;return 1;
    }

    // SYNC wakes on any interrupt request, even when that request is masked.
    // The wake-up consumes a cycle; an enabled interrupt is taken on the next
    // instruction boundary just as on the hardware.
    if(sync_wait_){
        if(nmi_pending_ || firq_ || irq_) sync_wait_=false;
        cycles_++;return 1;
    }

    if(nmi_pending_){nmi_pending_=false;fullStack(s_);cc_|=I|F;pc_=r16(0xfffc);cycles_+=19;return 19;}
    if(firq_ && !(cc_&F)){interruptFast();cycles_+=10;return 10;}
    if(irq_ && !(cc_&I)){interruptFull(0xfff8);cycles_+=19;return 19;}
    u8 op=fetch8(); if(op==0x10||op==0x11){u8 x=fetch8();int c=execPage(op,x);cycles_+=c;return c;}
    int c=2,ex=0;u16 ea=0;
    if(op<=0x0f){ea=direct();unaryMem(op,ea);c=(op==0x0e?3:6);goto done;}
    if(op>=0x40&&op<=0x4f){unaryReg(op,a_);c=2;goto done;}
    if(op>=0x50&&op<=0x5f){unaryReg(op,b_);c=2;goto done;}
    if(op>=0x60&&op<=0x6f){ea=indexed(ex);unaryMem(op,ea);c=(op==0x6e?3:6)+ex;goto done;}
    if(op>=0x70&&op<=0x7f){ea=extended();unaryMem(op,ea);c=(op==0x7e?4:7);goto done;}
    if(op>=0x20&&op<=0x2f){s8 d=s8(fetch8());if(cond(op&15))pc_=u16(pc_+d);c=3;goto done;}
    switch(op){
      case 0x12:c=2;break;case 0x13:sync_wait_=true;c=2;break;case 0x16:{s16 d=s16(fetch16());pc_=u16(pc_+d);c=5;}break;
      case 0x17:{s16 d=s16(fetch16());push16(s_,pc_);pc_=u16(pc_+d);c=9;}break;
      case 0x19:{u8 adj=0;bool oldc=cc_&C;if((a_&0xf)>9||(cc_&H))adj|=6;if(a_>0x99||oldc)adj|=0x60;unsigned r=a_+adj;a_=u8(r);cc_&=~(N|Z|V);setNZ8(a_);if(r&0x100)cc_|=C;c=2;}break;
      case 0x1a:cc_|=fetch8();c=3;break;case 0x1c:cc_&=fetch8();c=3;break;case 0x1d:{a_=(b_&0x80)?0xff:0;cc_&=~(N|Z|V);setNZ16((u16(a_)<<8)|b_);c=2;}break;
      case 0x1e:case 0x1f:{u8 p=fetch8();int src=p>>4,dst=p&15;bool s8r=src>=8,d8r=dst>=8;if(op==0x1f){if(s8r==d8r){if(s8r)setReg8(dst,getReg8(src));else setReg16(dst,getReg16(src));}}else if(s8r==d8r){if(s8r){u8 t=getReg8(src);setReg8(src,getReg8(dst));setReg8(dst,t);}else{u16 t=getReg16(src);setReg16(src,getReg16(dst));setReg16(dst,t);}}c=op==0x1e?8:6;}break;
      case 0x30:x_=indexed(ex);cc_&=~Z;if(!x_)cc_|=Z;c=4+ex;break;case 0x31:y_=indexed(ex);cc_&=~Z;if(!y_)cc_|=Z;c=4+ex;break;case 0x32:s_=indexed(ex);c=4+ex;break;case 0x33:u_=indexed(ex);c=4+ex;break;
      case 0x34:case 0x36:{u8 m=fetch8();u16&sp=(op==0x34)?s_:u_;int n=0;if(m&0x80){push16(sp,pc_);n+=2;}if(m&0x40){push16(sp,(op==0x34)?u_:s_);n+=2;}if(m&0x20){push16(sp,y_);n+=2;}if(m&0x10){push16(sp,x_);n+=2;}if(m&8){push8(sp,dp_);n++;}if(m&4){push8(sp,b_);n++;}if(m&2){push8(sp,a_);n++;}if(m&1){push8(sp,cc_);n++;}c=5+n;}break;
      case 0x35:case 0x37:{u8 m=fetch8();u16&sp=(op==0x35)?s_:u_;int n=0;if(m&1){cc_=pull8(sp);n++;}if(m&2){a_=pull8(sp);n++;}if(m&4){b_=pull8(sp);n++;}if(m&8){dp_=pull8(sp);n++;}if(m&0x10){x_=pull16(sp);n+=2;}if(m&0x20){y_=pull16(sp);n+=2;}if(m&0x40){if(op==0x35)u_=pull16(sp);else s_=pull16(sp);n+=2;}if(m&0x80){pc_=pull16(sp);n+=2;}c=5+n;}break;
      case 0x39:pc_=pull16(s_);c=5;break;case 0x3a:x_=u16(x_+b_);c=3;break;
      case 0x3b:{cc_=pull8(s_);if(cc_&E){a_=pull8(s_);b_=pull8(s_);dp_=pull8(s_);x_=pull16(s_);y_=pull16(s_);u_=pull16(s_);c=15;}else c=6;pc_=pull16(s_);}break;
      case 0x3c:{u8 m=fetch8();cc_&=m;fullStack(s_);cwai_wait_=true;c=20;}break;
      case 0x3d:{u16 r=u16(a_)*u16(b_);a_=r>>8;b_=u8(r);cc_&=~(Z|C);if(!r)cc_|=Z;if(r&0x80)cc_|=C;c=11;}break;
      case 0x3f:fullStack(s_);cc_|=I|F;pc_=r16(0xfffa);c=19;break;
      default:{
        if(op<0x80){++unsupported_opcodes_;c=1;break;}
        int hi=op>>4, lo=op&15; int mode=hi&3; bool groupB=hi>=0xC; bool imm=(mode==0);
        auto addr8=[&](){if(mode==1)return direct();if(mode==2)return indexed(ex);return extended();};
        auto get8=[&](){if(imm)return fetch8();ea=addr8();return r8(ea);};
        auto get16m=[&](){if(imm)return fetch16();ea=addr8();return r16(ea);};
        if(!groupB){
          switch(lo){
            case 0:a_=sub8(a_,get8(),false);break;case 1:{u8 q=get8();sub8(a_,q,false);}break;case 2:a_=sub8(a_,get8(),true);break;
            case 3:{u16 d=(u16(a_)<<8)|b_;d=sub16(d,get16m());a_=d>>8;b_=d;}break;
            case 4:a_&=get8();cc_&=~(N|Z|V);setNZ8(a_);break;case 5:{u8 q=a_&get8();cc_&=~(N|Z|V);setNZ8(q);}break;
            case 6:a_=get8();cc_&=~(N|Z|V);setNZ8(a_);break;
            case 7:if(!imm){ea=addr8();w8(ea,a_);cc_&=~(N|Z|V);setNZ8(a_);}else ++unsupported_opcodes_;break;
            case 8:a_^=get8();cc_&=~(N|Z|V);setNZ8(a_);break;case 9:a_=add8(a_,get8(),true);break;case 10:a_|=get8();cc_&=~(N|Z|V);setNZ8(a_);break;case 11:a_=add8(a_,get8(),false);break;
            case 12:{u16 q=get16m();sub16(x_,q);}break;
            case 13:if(imm){s8 d=s8(fetch8());push16(s_,pc_);pc_=u16(pc_+d);}else{ea=addr8();push16(s_,pc_);pc_=ea;}break;
            case 14:x_=get16m();cc_&=~(N|Z|V);setNZ16(x_);break;
            case 15:if(!imm){ea=addr8();w8(ea,x_>>8);w8(u16(ea+1),u8(x_));cc_&=~(N|Z|V);setNZ16(x_);}else ++unsupported_opcodes_;break;
          }
        }else{
          switch(lo){case 0:b_=sub8(b_,get8(),false);break;case 1:{u8 q=get8();sub8(b_,q,false);}break;case 2:b_=sub8(b_,get8(),true);break;
            case 3:{u16 d=(u16(a_)<<8)|b_;d=add16(d,get16m());a_=d>>8;b_=d;}break;case 4:b_&=get8();cc_&=~(N|Z|V);setNZ8(b_);break;case 5:{u8 q=b_&get8();cc_&=~(N|Z|V);setNZ8(q);}break;case 6:b_=get8();cc_&=~(N|Z|V);setNZ8(b_);break;case 7:if(!imm){ea=addr8();w8(ea,b_);cc_&=~(N|Z|V);setNZ8(b_);}else ++unsupported_opcodes_;break;case 8:b_^=get8();cc_&=~(N|Z|V);setNZ8(b_);break;case 9:b_=add8(b_,get8(),true);break;case 10:b_|=get8();cc_&=~(N|Z|V);setNZ8(b_);break;case 11:b_=add8(b_,get8(),false);break;case 12:{u16 d=get16m();a_=d>>8;b_=d;cc_&=~(N|Z|V);setNZ16(d);}break;case 13:if(!imm){ea=addr8();u16 d=(u16(a_)<<8)|b_;w8(ea,u8(d>>8));w8(u16(ea+1),u8(d));cc_&=~(N|Z|V);setNZ16(d);}else ++unsupported_opcodes_;break;case 14:u_=get16m();cc_&=~(N|Z|V);setNZ16(u_);break;case 15:if(!imm){ea=addr8();w8(ea,u_>>8);w8(u16(ea+1),u8(u_));cc_&=~(N|Z|V);setNZ16(u_);}else ++unsupported_opcodes_;break;}
        }
        // 6809 arithmetic timing is wider for 16-bit ALU operations than
        // for 16-bit loads/stores.  Keep the group-A JSR/BSR timing separate
        // from group-B STD: both share low nibble D but are different opcodes.
        c = imm ? 2 : (mode==1 ? 4 : (mode==2 ? 4+ex : 5));
        if (!groupB) {
            if (lo==3 || lo==12) c += 2;       // SUBD, CMPX
            else if (lo>=14) c += 1;           // LDX/STX
            if (lo==13) c = imm ? 7 : (mode==1 ? 7 : (mode==2 ? 7+ex : 8)); // BSR/JSR
        } else {
            if (lo==3) c += 2;                 // ADDD
            else if (lo==12 || lo>=14 || (lo==13 && !imm)) c += 1; // LDD/STD/LDU/STU
            if (lo==13 && imm) c = 1;          // $CD is not a documented 6809 instruction
        }
      }break;
    }
done: cycles_+=c; return c;
}
}
