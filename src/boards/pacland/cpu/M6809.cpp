#include "M6809.h"

namespace board_pacland {

M6809::M6809():bus_(0),pc_(0),s_(0),u_(0),x_(0),y_(0),a_(0),b_(0),dp_(0),cc_(I|F),irq_(false),firq_(false),sync_(false),cwai_(false),total_cycles_(0),illegal_count_(0){}
u8 M6809::rd(u16 a){return bus_?bus_->read6809(a):0xff;} void M6809::wr(u16 a,u8 v){if(bus_)bus_->write6809(a,v);} u16 M6809::rd16(u16 a){return (u16)((rd(a)<<8)|rd((u16)(a+1)));}
u8 M6809::fetch8(){u8 v=rd(pc_);pc_++;return v;} u16 M6809::fetch16(){u16 v=(u16)(fetch8()<<8);return (u16)(v|fetch8());}
void M6809::push8(u16& sp,u8 v){wr(--sp,v);} void M6809::push16(u16& sp,u16 v){push8(sp,(u8)v);push8(sp,(u8)(v>>8));} u8 M6809::pull8(u16& sp){return rd(sp++);} u16 M6809::pull16(u16& sp){u16 h=pull8(sp);return (u16)((h<<8)|pull8(sp));}
void M6809::reset(){cc_=I|F;dp_=0;irq_=firq_=sync_=cwai_=false;s_=u_=x_=y_=0;a_=b_=0;pc_=rd16(0xfffe);total_cycles_=0;illegal_count_=0;}
u16 M6809::direct(){return (u16)(((u16)dp_<<8)|fetch8());} u16& M6809::indexReg(unsigned n){switch(n&3){default:case 0:return x_;case 1:return y_;case 2:return u_;case 3:return s_;}}

u16 M6809::indexed(int& extra){
    const u8 p=fetch8(); u16& r=indexReg((p>>5)&3);
    if(!(p&0x80)){int off=p&0x1f;if(off&0x10)off-=0x20;extra+=1;return (u16)(r+off);}
    const bool ind=(p&0x10)!=0; const unsigned m=p&0x0f; u16 ea=0; bool valid=true;
    switch(m){
        case 0:ea=r;r++;extra+=2;break; case 1:ea=r;r+=2;extra+=3;break;
        case 2:r--;ea=r;extra+=2;break; case 3:r-=2;ea=r;extra+=3;break;
        case 4:ea=r;break; case 5:ea=(u16)(r+(s8)b_);extra+=1;break; case 6:ea=(u16)(r+(s8)a_);extra+=1;break;
        case 7:valid=false;ea=0;++illegal_count_;break;
        case 8:ea=(u16)(r+(s8)fetch8());extra+=1;break; case 9:ea=(u16)(r+(s16)fetch16());extra+=4;break;
        case 10:valid=false;ea=0;++illegal_count_;break;
        case 11:ea=(u16)(r+(s16)((a_<<8)|b_));extra+=4;break;
        case 12:{const s8 off=(s8)fetch8();ea=(u16)(pc_+off);extra+=1;break;}
        case 13:{const s16 off=(s16)fetch16();ea=(u16)(pc_+off);extra+=5;break;}
        case 14:valid=false;ea=0;++illegal_count_;break;
        case 15:ea=fetch16();extra+=5;break;
    }
    if(ind && valid){ea=rd16(ea);extra+=3;} return ea;
}

bool M6809::cond(unsigned c) const {bool n=cc_&N,z=cc_&Z,v=cc_&V,cy=cc_&C;switch(c&15){case 0:return true;case 1:return false;case 2:return !cy&&!z;case 3:return cy||z;case 4:return !cy;case 5:return cy;case 6:return !z;case 7:return z;case 8:return !v;case 9:return v;case 10:return !n;case 11:return n;case 12:return n==v;case 13:return n!=v;case 14:return !z&&(n==v);default:return z||(n!=v);}}
void M6809::setNZ8(u8 v){cc_&=~(N|Z);if(v&0x80)cc_|=N;if(!v)cc_|=Z;} void M6809::setNZ16(u16 v){cc_&=~(N|Z);if(v&0x8000)cc_|=N;if(!v)cc_|=Z;}
u8 M6809::neg8(u8 v){u16 r=(u16)(0-v);cc_&=~(N|Z|V|C);u8 q=(u8)r;setNZ8(q);if(v==0x80)cc_|=V;if(v)cc_|=C;return q;}
u8 M6809::com8(u8 v){u8 q=(u8)~v;cc_&=~(N|Z|V);setNZ8(q);cc_|=C;return q;}
u8 M6809::lsr8(u8 v){u8 c=v&1,q=v>>1;cc_&=~(N|Z|C);if(!q)cc_|=Z;if(c)cc_|=C;return q;}
u8 M6809::ror8(u8 v){u8 cin=(cc_&C)?0x80:0,c=v&1,q=(v>>1)|cin;cc_&=~(N|Z|C);setNZ8(q);if(c)cc_|=C;return q;}
u8 M6809::asr8(u8 v){u8 c=v&1,q=(v>>1)|(v&0x80);cc_&=~(N|Z|C);setNZ8(q);if(c)cc_|=C;return q;}
u8 M6809::asl8(u8 v){u16 r=(u16)v<<1;u8 q=(u8)r;cc_&=~(N|Z|V|C);setNZ8(q);if(r&0x100)cc_|=C;if(((cc_&N)!=0)!=((cc_&C)!=0))cc_|=V;return q;}
u8 M6809::rol8(u8 v){u16 r=((u16)v<<1)|((cc_&C)?1:0);u8 q=(u8)r;cc_&=~(N|Z|V|C);setNZ8(q);if(r&0x100)cc_|=C;if(((cc_&N)!=0)!=((cc_&C)!=0))cc_|=V;return q;}
u8 M6809::dec8(u8 v){u8 q=(u8)(v-1);cc_&=~(N|Z|V);setNZ8(q);if(v==0x80)cc_|=V;return q;} u8 M6809::inc8(u8 v){u8 q=(u8)(v+1);cc_&=~(N|Z|V);setNZ8(q);if(v==0x7f)cc_|=V;return q;} void M6809::tst8(u8 v){cc_&=~(N|Z|V);setNZ8(v);} u8 M6809::clr8(){cc_&=~(N|V|C);cc_|=Z;return 0;}
u8 M6809::sub8(u8 a,u8 b,unsigned br){unsigned bb=(unsigned)b+br;u16 r=(u16)((unsigned)a-bb);u8 q=(u8)r;cc_&=~(N|Z|V|C);setNZ8(q);if((unsigned)a<bb)cc_|=C;if(((a^b)&(a^q)&0x80)!=0)cc_|=V;return q;}
u16 M6809::sub16(u16 a,u16 b){u32 r=(u32)a-(u32)b;u16 q=(u16)r;cc_&=~(N|Z|V|C);setNZ16(q);if(a<b)cc_|=C;if(((a^b)&(a^q)&0x8000)!=0)cc_|=V;return q;}
u8 M6809::add8(u8 a,u8 b,unsigned ci){unsigned r=(unsigned)a+b+ci;u8 q=(u8)r;cc_&=~(H|N|Z|V|C);setNZ8(q);if(((a&15)+(b&15)+ci)&0x10)cc_|=H;if(r&0x100)cc_|=C;if((~(a^b)&(a^q)&0x80)!=0)cc_|=V;return q;}
u16 M6809::add16(u16 a,u16 b){u32 r=(u32)a+b;u16 q=(u16)r;cc_&=~(N|Z|V|C);setNZ16(q);if(r&0x10000)cc_|=C;if((~(a^b)&(a^q)&0x8000)!=0)cc_|=V;return q;}
u8 M6809::logic8(u8 v){cc_&=~(N|Z|V);setNZ8(v);return v;} u16 M6809::load16(u16 v){cc_&=~(N|Z|V);setNZ16(v);return v;}

void M6809::interrupt(u16 vector,bool fast){sync_=false;if(cwai_){cwai_=false;}else if(fast){cc_&=~E;push16(s_,pc_);push8(s_,cc_);}else{cc_|=E;push16(s_,pc_);push16(s_,u_);push16(s_,y_);push16(s_,x_);push8(s_,dp_);push8(s_,b_);push8(s_,a_);push8(s_,cc_);} if(fast)cc_|=I|F;else cc_|=I;pc_=rd16(vector);}

u16 M6809::eaForMode(int mode,int& extra){if(mode==1)return direct();if(mode==2)return indexed(extra);if(mode==3)return fetch16();return 0;}
u8 M6809::readForMode(int mode,u16& ea,int& extra){if(mode==0)return fetch8();ea=eaForMode(mode,extra);return rd(ea);}u16 M6809::read16ForMode(int mode,u16& ea,int& extra){if(mode==0)return fetch16();ea=eaForMode(mode,extra);return rd16(ea);}

int M6809::groupA(u8 op,int mode){
    int ex=0;u16 ea=0;const unsigned lo=op&15;const int base=mode==0?2:mode==1?4:mode==2?4:5;u8 v;u16 w;
    switch(lo){
      case 0:v=readForMode(mode,ea,ex);a_=sub8(a_,v);return base+ex;
      case 1:v=readForMode(mode,ea,ex);sub8(a_,v);return base+ex;
      case 2:v=readForMode(mode,ea,ex);a_=sub8(a_,v,(cc_&C)?1:0);return base+ex;
      case 3:w=read16ForMode(mode,ea,ex);{u16 d=(u16)((a_<<8)|b_);d=sub16(d,w);a_=d>>8;b_=d;}return base+2+ex;
      case 4:v=readForMode(mode,ea,ex);a_=logic8(a_&v);return base+ex;
      case 5:v=readForMode(mode,ea,ex);logic8(a_&v);return base+ex;
      case 6:v=readForMode(mode,ea,ex);a_=logic8(v);return base+ex;
      case 7:
        if(mode==0){ea=pc_++;logic8(a_);wr(ea,a_);return 2;}
        ea=eaForMode(mode,ex);logic8(a_);wr(ea,a_);return base+ex;
      case 8:v=readForMode(mode,ea,ex);a_=logic8(a_^v);return base+ex;
      case 9:v=readForMode(mode,ea,ex);a_=add8(a_,v,(cc_&C)?1:0);return base+ex;
      case 10:v=readForMode(mode,ea,ex);a_=logic8(a_|v);return base+ex;
      case 11:v=readForMode(mode,ea,ex);a_=add8(a_,v);return base+ex;
      case 12:w=read16ForMode(mode,ea,ex);sub16(x_,w);return base+2+ex;
      case 13:
        if(mode==0){const s8 d=(s8)fetch8();push16(s_,pc_);pc_=(u16)(pc_+d);return 7;}
        ea=eaForMode(mode,ex);push16(s_,pc_);pc_=ea;return base+3+ex;
      case 14:w=read16ForMode(mode,ea,ex);x_=load16(w);return base+1+ex;
      case 15:
        if(mode==0){ea=pc_;pc_=(u16)(pc_+2);load16(x_);wr(ea,(u8)(x_>>8));wr((u16)(ea+1),(u8)x_);return 2;}
        ea=eaForMode(mode,ex);load16(x_);wr(ea,(u8)(x_>>8));wr((u16)(ea+1),(u8)x_);return base+1+ex;
    }
    return 2;
}
int M6809::groupB(u8 op,int mode){
    int ex=0;u16 ea=0;const unsigned lo=op&15;const int base=mode==0?2:mode==1?4:mode==2?4:5;u8 v;u16 w;
    switch(lo){
      case 0:v=readForMode(mode,ea,ex);b_=sub8(b_,v);return base+ex;
      case 1:v=readForMode(mode,ea,ex);sub8(b_,v);return base+ex;
      case 2:v=readForMode(mode,ea,ex);b_=sub8(b_,v,(cc_&C)?1:0);return base+ex;
      case 3:w=read16ForMode(mode,ea,ex);{u16 d=(u16)((a_<<8)|b_);d=add16(d,w);a_=d>>8;b_=d;}return base+2+ex;
      case 4:v=readForMode(mode,ea,ex);b_=logic8(b_&v);return base+ex;
      case 5:v=readForMode(mode,ea,ex);logic8(b_&v);return base+ex;
      case 6:v=readForMode(mode,ea,ex);b_=logic8(v);return base+ex;
      case 7:
        if(mode==0){ea=pc_++;logic8(b_);wr(ea,b_);return 2;}
        ea=eaForMode(mode,ex);logic8(b_);wr(ea,b_);return base+ex;
      case 8:v=readForMode(mode,ea,ex);b_=logic8(b_^v);return base+ex;
      case 9:v=readForMode(mode,ea,ex);b_=add8(b_,v,(cc_&C)?1:0);return base+ex;
      case 10:v=readForMode(mode,ea,ex);b_=logic8(b_|v);return base+ex;
      case 11:v=readForMode(mode,ea,ex);b_=add8(b_,v);return base+ex;
      case 12:w=read16ForMode(mode,ea,ex);{u16 d=load16(w);a_=d>>8;b_=d;}return base+1+ex;
      case 13:
        if(mode==0){ea=pc_;pc_=(u16)(pc_+2);const u16 d=(u16)((a_<<8)|b_);load16(d);wr(ea,a_);wr((u16)(ea+1),b_);return 2;}
        ea=eaForMode(mode,ex);{const u16 d=(u16)((a_<<8)|b_);load16(d);wr(ea,a_);wr((u16)(ea+1),b_);}return base+1+ex;
      case 14:w=read16ForMode(mode,ea,ex);u_=load16(w);return base+1+ex;
      case 15:
        if(mode==0){ea=pc_;pc_=(u16)(pc_+2);load16(u_);wr(ea,(u8)(u_>>8));wr((u16)(ea+1),(u8)u_);return 3;}
        ea=eaForMode(mode,ex);load16(u_);wr(ea,(u8)(u_>>8));wr((u16)(ea+1),(u8)u_);return base+1+ex;
    }
    return 2;
}

unsigned M6809::getRegCode(unsigned c,bool& wide) const{
    wide=c<8;switch(c){case 0:return (a_<<8)|b_;case 1:return x_;case 2:return y_;case 3:return u_;case 4:return s_;case 5:return pc_;case 8:wide=false;return a_;case 9:wide=false;return b_;case 10:wide=false;return cc_;case 11:wide=false;return dp_;default:return 0xff;}
}
void M6809::setRegCode(unsigned c,unsigned v,bool wide){(void)wide;switch(c){case 0:a_=(u8)(v>>8);b_=(u8)v;break;case 1:x_=(u16)v;break;case 2:y_=(u16)v;break;case 3:u_=(u16)v;break;case 4:s_=(u16)v;break;case 5:pc_=(u16)v;break;case 8:a_=(u8)v;break;case 9:b_=(u8)v;break;case 10:cc_=(u8)v;break;case 11:dp_=(u8)v;break;default:break;}}


int M6809::executePrefix10(){
    const u8 op=fetch8();
    if(op>=0x21&&op<=0x2f){
        const s16 d=(s16)fetch16(); const bool take=cond(op&15);
        if(take)pc_=(u16)(pc_+d);
        // LBRN is always 5; other long conditional branches take one extra
        // cycle when the branch is actually taken on the 6809.
        return 5 + ((op!=0x21 && take)?1:0);
    }
    if(op==0x3f){cc_|=E;push16(s_,pc_);push16(s_,u_);push16(s_,y_);push16(s_,x_);push8(s_,dp_);push8(s_,b_);push8(s_,a_);push8(s_,cc_);pc_=rd16(0xfff4);return 20;}
    const int mode=(op>>4)&3;int ex=0;u16 ea=0,w=0;
    if((op&0xcf)==0x83){w=read16ForMode(mode,ea,ex);sub16((u16)((a_<<8)|b_),w);return (mode==0?5:mode==1?7:mode==2?7:8)+ex;}
    if((op&0xcf)==0x8c){w=read16ForMode(mode,ea,ex);sub16(y_,w);return (mode==0?5:mode==1?7:mode==2?7:8)+ex;}
    if((op&0xcf)==0x8e){w=read16ForMode(mode,ea,ex);y_=load16(w);return (mode==0?4:mode==1?6:mode==2?6:7)+ex;}
    if((op&0xcf)==0x8f){
        if(mode==0){ea=pc_;pc_=(u16)(pc_+2);load16(y_);wr(ea,(u8)(y_>>8));wr((u16)(ea+1),(u8)y_);return 4;}
        ea=eaForMode(mode,ex);load16(y_);wr(ea,(u8)(y_>>8));wr((u16)(ea+1),(u8)y_);return (mode==1?6:mode==2?6:7)+ex;
    }
    if((op&0xcf)==0xce){w=read16ForMode(mode,ea,ex);s_=load16(w);return (mode==0?4:mode==1?6:mode==2?6:7)+ex;}
    if((op&0xcf)==0xcf){
        if(mode==0){ea=pc_;pc_=(u16)(pc_+2);load16(s_);wr(ea,(u8)(s_>>8));wr((u16)(ea+1),(u8)s_);return 4;}
        ea=eaForMode(mode,ex);load16(s_);wr(ea,(u8)(s_>>8));wr((u16)(ea+1),(u8)s_);return (mode==1?6:mode==2?6:7)+ex;
    }
    ++illegal_count_; return 2;
}
int M6809::executePrefix11(){
    const u8 op=fetch8();
    if(op==0x3f){cc_|=E;push16(s_,pc_);push16(s_,u_);push16(s_,y_);push16(s_,x_);push8(s_,dp_);push8(s_,b_);push8(s_,a_);push8(s_,cc_);pc_=rd16(0xfff2);return 20;}
    const int mode=(op>>4)&3;int ex=0;u16 ea=0,w=0;
    if((op&0xcf)==0x83){w=read16ForMode(mode,ea,ex);sub16(u_,w);return (mode==0?5:mode==1?7:mode==2?7:8)+ex;}
    if((op&0xcf)==0x8c){w=read16ForMode(mode,ea,ex);sub16(s_,w);return (mode==0?5:mode==1?7:mode==2?7:8)+ex;}
    ++illegal_count_; return 2;
}

int M6809::step(){
 // SYNC resumes on any interrupt request, even when the corresponding mask
 // bit prevents the interrupt from being taken.
 if(sync_ && (irq_||firq_)) sync_=false;
 if(firq_&&!(cc_&F)){const bool fromCwai=cwai_;interrupt(0xfff6,true);const int c=fromCwai?7:10;total_cycles_+=c;return c;}
 if(irq_&&!(cc_&I)){const bool fromCwai=cwai_;interrupt(0xfff8,false);const int c=fromCwai?7:19;total_cycles_+=c;return c;}
 if(sync_||cwai_){total_cycles_++;return 1;}
 u8 op=fetch8();int cyc=2;
 if(op==0x10)cyc=executePrefix10(); else if(op==0x11)cyc=executePrefix11();
 else if(op<=0x0f){
    // Only the documented direct-memory unary operations consume an address byte.
    // 0x01 is an observed/legacy 6809 NEG alias used by established cores; the
    // remaining holes are one-byte illegal opcodes and must not desynchronise PC.
    if(op==0x02||op==0x05||op==0x0b){++illegal_count_;cyc=2;}
    else {u16 ea=direct();u8 v=rd(ea);switch(op){case 0x00:case 0x01:v=neg8(v);wr(ea,v);cyc=6;break;case 0x03:v=com8(v);wr(ea,v);cyc=6;break;case 0x04:v=lsr8(v);wr(ea,v);cyc=6;break;case 0x06:v=ror8(v);wr(ea,v);cyc=6;break;case 0x07:v=asr8(v);wr(ea,v);cyc=6;break;case 0x08:v=asl8(v);wr(ea,v);cyc=6;break;case 0x09:v=rol8(v);wr(ea,v);cyc=6;break;case 0x0a:v=dec8(v);wr(ea,v);cyc=6;break;case 0x0c:v=inc8(v);wr(ea,v);cyc=6;break;case 0x0d:tst8(v);cyc=6;break;case 0x0e:pc_=ea;cyc=3;break;case 0x0f:wr(ea,clr8());cyc=6;break;default:cyc=2;break;}}
 }
 else if(op==0x12)cyc=2; else if(op==0x13){sync_=true;cyc=4;} else if(op==0x14||op==0x15||op==0x18||op==0x1b){++illegal_count_;cyc=2;} else if(op==0x16){s16 d=(s16)fetch16();pc_=(u16)(pc_+d);cyc=5;} else if(op==0x17){s16 d=(s16)fetch16();push16(s_,pc_);pc_=(u16)(pc_+d);cyc=9;}
 else if(op==0x19){unsigned msn=a_>>4,lsn=a_&15,cf=0;if(lsn>9||(cc_&H)){cf|=6;}if((msn>8 && lsn>9) || (msn>9) || (cc_&C)){cf|=0x60;}u16 r=a_+cf;cc_&=~(N|Z|V);if(r&0x100)cc_|=C;a_=(u8)r;setNZ8(a_);cyc=2;}
 else if(op==0x1a){cc_|=fetch8();cyc=3;} else if(op==0x1c){cc_&=fetch8();cyc=3;} else if(op==0x1d){a_=(b_&0x80)?0xff:0;setNZ16((u16)((a_<<8)|b_));cyc=2;}
 else if(op==0x1e||op==0x1f){u8 p=fetch8();const unsigned sc=p>>4,dc=p&15;bool sw,dw;unsigned sv=getRegCode(sc,sw),dv=getRegCode(dc,dw);if(sw!=dw){sv=dv=0xff;}if(op==0x1e){setRegCode(sc,dv,sw);setRegCode(dc,sv,dw);cyc=8;}else{setRegCode(dc,sv,dw);cyc=6;}}
 else if(op>=0x20&&op<=0x2f){s8 d=(s8)fetch8();if(cond(op&15))pc_=(u16)(pc_+d);cyc=3;}
 else if(op>=0x30&&op<=0x33){int ex=0;u16 e=indexed(ex);if(op==0x30){x_=e;cc_&=~Z;if(!x_)cc_|=Z;}else if(op==0x31){y_=e;cc_&=~Z;if(!y_)cc_|=Z;}else if(op==0x32)s_=e;else u_=e;cyc=4+ex;}
 else if(op>=0x34&&op<=0x37){u8 m=fetch8();bool pull=(op&1)!=0;u16& sp=(op&2)?u_:s_;u16& other=(op&2)?s_:u_;int n=5;auto P8=[&](u8 v){push8(sp,v);n++;};auto P16=[&](u16 v){push16(sp,v);n+=2;};auto L8=[&]()->u8{n++;return pull8(sp);};auto L16=[&]()->u16{n+=2;return pull16(sp);};if(!pull){if(m&0x80)P16(pc_);if(m&0x40)P16(other);if(m&0x20)P16(y_);if(m&0x10)P16(x_);if(m&8)P8(dp_);if(m&4)P8(b_);if(m&2)P8(a_);if(m&1)P8(cc_);}else{if(m&1)cc_=L8();if(m&2)a_=L8();if(m&4)b_=L8();if(m&8)dp_=L8();if(m&0x10)x_=L16();if(m&0x20)y_=L16();if(m&0x40)other=L16();if(m&0x80)pc_=L16();}cyc=n;}
 else if(op==0x38){++illegal_count_;cyc=2;}else if(op==0x39){pc_=pull16(s_);cyc=5;}else if(op==0x3a){x_=(u16)(x_+b_);cyc=3;}else if(op==0x3b){cc_=pull8(s_);if(cc_&E){a_=pull8(s_);b_=pull8(s_);dp_=pull8(s_);x_=pull16(s_);y_=pull16(s_);u_=pull16(s_);cyc=15;}else cyc=6;pc_=pull16(s_);}else if(op==0x3c){cc_&=fetch8();cc_|=E;push16(s_,pc_);push16(s_,u_);push16(s_,y_);push16(s_,x_);push8(s_,dp_);push8(s_,b_);push8(s_,a_);push8(s_,cc_);cwai_=true;cyc=20;}else if(op==0x3d){u16 r=(u16)a_*b_;a_=r>>8;b_=r;cc_&=~(Z|C);if(!r)cc_|=Z;if(r&0x80)cc_|=C;cyc=11;}else if(op==0x3e){++illegal_count_;cyc=2;}else if(op==0x3f){cc_|=E;push16(s_,pc_);push16(s_,u_);push16(s_,y_);push16(s_,x_);push8(s_,dp_);push8(s_,b_);push8(s_,a_);push8(s_,cc_);cc_|=I|F;pc_=rd16(0xfffa);cyc=19;}
 else if(op>=0x40&&op<=0x5f){u8& r=(op<0x50)?a_:b_;switch(op&15){case 0:r=neg8(r);break;case 3:r=com8(r);break;case 4:r=lsr8(r);break;case 6:r=ror8(r);break;case 7:r=asr8(r);break;case 8:r=asl8(r);break;case 9:r=rol8(r);break;case 10:r=dec8(r);break;case 12:r=inc8(r);break;case 13:tst8(r);break;case 15:r=clr8();break;default:++illegal_count_;break;}cyc=2;}
 else if(op>=0x60&&op<=0x6f){const unsigned lo=op&15;if(lo==1||lo==2||lo==5||lo==11){++illegal_count_;cyc=2;}else{int ex=0;u16 ea=indexed(ex);u8 v=rd(ea);switch(lo){case 0:v=neg8(v);wr(ea,v);break;case 3:v=com8(v);wr(ea,v);break;case 4:v=lsr8(v);wr(ea,v);break;case 6:v=ror8(v);wr(ea,v);break;case 7:v=asr8(v);wr(ea,v);break;case 8:v=asl8(v);wr(ea,v);break;case 9:v=rol8(v);wr(ea,v);break;case 10:v=dec8(v);wr(ea,v);break;case 12:v=inc8(v);wr(ea,v);break;case 13:tst8(v);break;case 14:pc_=ea;break;case 15:wr(ea,clr8());break;}cyc=(lo==14?3:6)+ex;}}
 else if(op>=0x70&&op<=0x7f){const unsigned lo=op&15;if(lo==1||lo==2||lo==5||lo==11){++illegal_count_;cyc=2;}else{u16 ea=fetch16();u8 v=rd(ea);switch(lo){case 0:v=neg8(v);wr(ea,v);break;case 3:v=com8(v);wr(ea,v);break;case 4:v=lsr8(v);wr(ea,v);break;case 6:v=ror8(v);wr(ea,v);break;case 7:v=asr8(v);wr(ea,v);break;case 8:v=asl8(v);wr(ea,v);break;case 9:v=rol8(v);wr(ea,v);break;case 10:v=dec8(v);wr(ea,v);break;case 12:v=inc8(v);wr(ea,v);break;case 13:tst8(v);break;case 14:pc_=ea;break;case 15:wr(ea,clr8());break;}cyc=lo==14?4:7;}}
 else if(op>=0x80&&op<=0xbf)cyc=groupA(op,(op>>4)-8); else if(op>=0xc0)cyc=groupB(op,(op>>4)-12);
 total_cycles_+=cyc;return cyc;
}
int M6809::run(int cycles){int used=0;while(used<cycles)used+=step();return used;}

} // namespace board_pacland
