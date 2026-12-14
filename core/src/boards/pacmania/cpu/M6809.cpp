#include "M6809.h"
#include <algorithm>

namespace board_pacmania {

M6809::M6809()
    : bus_context_(0), read_cb_(0), write_cb_(0),
      a_(0), b_(0), dp_(0), cc_(I|F), x_(0), y_(0), u_(0), s_(0), pc_(0),
      irq_(false), firq_(false), nmi_pending_(false), sync_wait_(false), cwai_wait_(false),
      total_cycles_(0), unsupported_opcodes_(0), indexed_extra_(0) {}

void M6809::setBus(void* context, ReadCallback read, WriteCallback write) {
    bus_context_ = context; read_cb_ = read; write_cb_ = write;
}

u8 M6809::read8(u16 a) const { return read_cb_ ? read_cb_(bus_context_,a) : 0xff; }
void M6809::write8(u16 a, u8 v) { if (write_cb_) write_cb_(bus_context_,a,v); }
u16 M6809::read16(u16 a) const { return static_cast<u16>((read8(a) << 8) | read8(static_cast<u16>(a+1))); }
u8 M6809::fetch8() { u8 v=read8(pc_); pc_++; return v; }
u16 M6809::fetch16() { u16 v=read16(pc_); pc_+=2; return v; }

void M6809::push8(u16& sp, u8 v) { sp--; write8(sp,v); }
void M6809::push16(u16& sp, u16 v) { push8(sp,static_cast<u8>(v)); push8(sp,static_cast<u8>(v>>8)); }
u8 M6809::pull8(u16& sp) { u8 v=read8(sp); sp++; return v; }
u16 M6809::pull16(u16& sp) { u16 hi=pull8(sp); return static_cast<u16>((hi<<8)|pull8(sp)); }

void M6809::reset() {
    a_=b_=dp_=0; x_=y_=u_=s_=0; cc_=I|F; irq_=firq_=false; nmi_pending_=false;
    sync_wait_=cwai_wait_=false; total_cycles_=0; unsupported_opcodes_=0; indexed_extra_=0;
    pc_=read16(0xfffe);
}

M6809::State M6809::state() const {
    State st={a_,b_,dp_,cc_,x_,y_,u_,s_,pc_,irq_,firq_,nmi_pending_,sync_wait_,cwai_wait_,total_cycles_};
    return st;
}
void M6809::setState(const State& st) {
    a_=st.a;b_=st.b;dp_=st.dp;cc_=st.cc;x_=st.x;y_=st.y;u_=st.u;s_=st.s;pc_=st.pc;
    irq_=st.irq;firq_=st.firq;nmi_pending_=st.nmiPending;sync_wait_=st.syncWait;cwai_wait_=st.cwaiWait;total_cycles_=st.totalCycles;
}

void M6809::setNZ8(u8 v) { cc_ &= static_cast<u8>(~(N|Z)); if (!v) cc_|=Z; if (v&0x80) cc_|=N; }
void M6809::setNZ16(u16 v) { cc_ &= static_cast<u8>(~(N|Z)); if (!v) cc_|=Z; if (v&0x8000) cc_|=N; }

u8 M6809::opAdd8(u8 lhs,u8 rhs,u8 carry,bool half) {
    unsigned r=static_cast<unsigned>(lhs)+rhs+carry; u8 out=static_cast<u8>(r);
    u8 keep=cc_ & static_cast<u8>(~(N|Z|V|C|(half?H:0)));
    cc_=keep;
    if (!out) cc_ |= Z;
    if (out & 0x80) cc_ |= N;
    if ((~(lhs^rhs)&(lhs^out)&0x80)!=0) cc_|=V;
    if (r&0x100) cc_|=C;
    if (half && (((lhs&0xf)+(rhs&0xf)+carry)&0x10)) cc_|=H;
    return out;
}

u8 M6809::opSub8(u8 lhs,u8 rhs,u8 borrow) {
    unsigned sub=static_cast<unsigned>(rhs)+borrow; unsigned r=static_cast<unsigned>(lhs)-sub; u8 out=static_cast<u8>(r);
    cc_ &= static_cast<u8>(~(N|Z|V|C));
    if (!out) cc_ |= Z;
    if (out & 0x80) cc_ |= N;
    if (((lhs^rhs)&(lhs^out)&0x80)!=0) cc_|=V;
    if (static_cast<unsigned>(lhs)<sub) cc_|=C;
    return out;
}

u16 M6809::opAdd16(u16 lhs,u16 rhs) {
    unsigned r=static_cast<unsigned>(lhs)+rhs; u16 out=static_cast<u16>(r);
    cc_ &= static_cast<u8>(~(N|Z|V|C)); setNZ16(out);
    if ((~(lhs ^ rhs) & (lhs ^ out) & 0x8000) != 0) cc_ |= V;
    if (r & 0x10000) cc_ |= C;
    return out;
}
u16 M6809::opSub16(u16 lhs,u16 rhs) {
    unsigned r=static_cast<unsigned>(lhs)-rhs; u16 out=static_cast<u16>(r);
    cc_ &= static_cast<u8>(~(N|Z|V|C)); setNZ16(out);
    if (((lhs ^ rhs) & (lhs ^ out) & 0x8000) != 0) cc_ |= V;
    if (lhs < rhs) cc_ |= C;
    return out;
}

u8 M6809::opNeg(u8 v){u8 r=static_cast<u8>(0-v);cc_&=static_cast<u8>(~(N|Z|V|C));setNZ8(r);if(v==0x80)cc_|=V;if(v)cc_|=C;return r;}
u8 M6809::opCom(u8 v){u8 r=static_cast<u8>(~v);cc_&=static_cast<u8>(~(N|Z|V));setNZ8(r);cc_|=C;return r;}
u8 M6809::opLsr(u8 v){u8 c=v&1;u8 r=v>>1;cc_&=static_cast<u8>(~(N|Z|C));if(!r)cc_|=Z;if(c)cc_|=C;return r;}
u8 M6809::opRor(u8 v){u8 oldc=(cc_&C)?0x80:0;u8 c=v&1;u8 r=static_cast<u8>((v>>1)|oldc);cc_&=static_cast<u8>(~(N|Z|C));setNZ8(r);if(c)cc_|=C;return r;}
u8 M6809::opAsr(u8 v){u8 c=v&1;u8 r=static_cast<u8>((v>>1)|(v&0x80));cc_&=static_cast<u8>(~(N|Z|C));setNZ8(r);if(c)cc_|=C;return r;}
u8 M6809::opAsl(u8 v){u8 c=(v>>7)&1;u8 r=static_cast<u8>(v<<1);cc_&=static_cast<u8>(~(N|Z|V|C));setNZ8(r);if(c)cc_|=C;if(((cc_&N)?1:0)^c)cc_|=V;return r;}
u8 M6809::opRol(u8 v){u8 c=(v>>7)&1;u8 oldc=(cc_&C)?1:0;u8 r=static_cast<u8>((v<<1)|oldc);cc_&=static_cast<u8>(~(N|Z|V|C));setNZ8(r);if(c)cc_|=C;if(((cc_&N)?1:0)^c)cc_|=V;return r;}
u8 M6809::opDec(u8 v){u8 r=static_cast<u8>(v-1);cc_&=static_cast<u8>(~(N|Z|V));setNZ8(r);if(v==0x80)cc_|=V;return r;}
u8 M6809::opInc(u8 v){u8 r=static_cast<u8>(v+1);cc_&=static_cast<u8>(~(N|Z|V));setNZ8(r);if(v==0x7f)cc_|=V;return r;}
void M6809::opTst(u8 v){cc_&=static_cast<u8>(~(N|Z|V));setNZ8(v);}
u8 M6809::opClr(){cc_&=static_cast<u8>(~(N|V|C));cc_|=Z;return 0;}

u16& M6809::indexReg(unsigned sel) { switch(sel&3){default:case 0:return x_;case 1:return y_;case 2:return u_;case 3:return s_;} }
u16 M6809::directEA(){return static_cast<u16>((dp_<<8)|fetch8());}
u16 M6809::extendedEA(){return fetch16();}

u16 M6809::indexedEA() {
    indexed_extra_=0; const u8 p=fetch8();
    unsigned sel=(p>>5)&3; u16& r=indexReg(sel);
    if (!(p&0x80)) { int off=p&0x1f; if(off&0x10) off-=0x20; indexed_extra_=1; return static_cast<u16>(r+off); }
    const bool ind=(p&0x10)!=0; const u8 mode=p&0x0f; u16 ea=0;
    switch(mode) {
        case 0x0: ea=r; r=static_cast<u16>(r+1); indexed_extra_=2; break;
        case 0x1: ea=r; r=static_cast<u16>(r+2); indexed_extra_=3; break;
        case 0x2: r=static_cast<u16>(r-1); ea=r; indexed_extra_=2; break;
        case 0x3: r=static_cast<u16>(r-2); ea=r; indexed_extra_=3; break;
        case 0x4: ea=r; break;
        case 0x5: ea=static_cast<u16>(r+static_cast<s8>(b_)); indexed_extra_=1; break;
        case 0x6: ea=static_cast<u16>(r+static_cast<s8>(a_)); indexed_extra_=1; break;
        case 0x7: ea=r; break;
        case 0x8: ea=static_cast<u16>(r+static_cast<s8>(fetch8())); indexed_extra_=1; break;
        case 0x9: ea=static_cast<u16>(r+static_cast<s16>(fetch16())); indexed_extra_=4; break;
        case 0xa: ea=r; break;
        case 0xb: ea=static_cast<u16>(r+static_cast<s16>((a_<<8)|b_)); indexed_extra_=4; break;
        case 0xc: ea=static_cast<u16>(pc_+static_cast<s8>(fetch8())); indexed_extra_=1; break;
        case 0xd: ea=static_cast<u16>(pc_+static_cast<s16>(fetch16())); indexed_extra_=5; break;
        case 0xe: ea=r; break;
        case 0xf:
            ea=ind?fetch16():r;
            // Extended indirect [nn] is the one indexed form whose published
            // five-cycle surcharge already includes the memory indirection.
            // Keep two cycles here; the common indirect path below adds three.
            indexed_extra_=2;
            break;
    }
    if(ind){ea=read16(ea);indexed_extra_+=3;} return ea;
}

u16 M6809::eaForMode(int mode){if(mode==1)return directEA();if(mode==2)return indexedEA();if(mode==3)return extendedEA();return 0;}
u8 M6809::operand8ForMode(int mode,u16& ea){if(mode==0)return fetch8();ea=eaForMode(mode);return read8(ea);}
u16 M6809::operand16ForMode(int mode,u16& ea){if(mode==0)return fetch16();ea=eaForMode(mode);return read16(ea);}

bool M6809::branchCondition(u8 low) const {
    bool c=cc_&C,z=cc_&Z,v=cc_&V,n=cc_&N;
    switch(low&0xf){case 0x0:return true;case 0x1:return false;case 0x2:return !c&&!z;case 0x3:return c||z;case 0x4:return !c;case 0x5:return c;case 0x6:return !z;case 0x7:return z;case 0x8:return !v;case 0x9:return v;case 0xa:return !n;case 0xb:return n;case 0xc:return n==v;case 0xd:return n!=v;case 0xe:return !z&&(n==v);case 0xf:return z||(n!=v);}return false;
}

void M6809::pushEntireState(){cc_|=E;push16(s_,pc_);push16(s_,u_);push16(s_,y_);push16(s_,x_);push8(s_,dp_);push8(s_,b_);push8(s_,a_);push8(s_,cc_);}

int M6809::serviceInterrupts(){
    // SYNC acknowledges any interrupt request, masked or not, then spends one
    // E-cycle leaving the synchronized state.  Interrupt recognition happens
    // at the following instruction boundary.
    if(sync_wait_ && (nmi_pending_ || firq_ || irq_)){sync_wait_=false;return 1;}

    if(nmi_pending_){
        nmi_pending_=false;
        const bool fromCwai=cwai_wait_;
        if(!fromCwai) pushEntireState();
        cwai_wait_=false;
        cc_|=I|F;
        pc_=read16(0xfffc);
        return fromCwai?4:19;
    }
    if(firq_ && !(cc_&F)){
        const bool fromCwai=cwai_wait_;
        if(!fromCwai){cc_&=static_cast<u8>(~E);push16(s_,pc_);push8(s_,cc_);}
        cwai_wait_=false;cc_|=I|F;pc_=read16(0xfff6);return fromCwai?4:10;
    }
    if(irq_ && !(cc_&I)){
        const bool fromCwai=cwai_wait_;
        if(!fromCwai) pushEntireState();
        cwai_wait_=false;
        cc_|=I;
        pc_=read16(0xfff8);
        return fromCwai?4:19;
    }
    return 0;
}

u16 M6809::getRegCode(u8 code,bool& is8) const {
    // NMOS 6809 TFR/EXG bus behavior: 8-bit A/B read back as $FFxx,
    // while CC/DP are duplicated in both bytes for 8->16 transfers.
    is8=false;
    switch(code&0xf){
        case 0:return static_cast<u16>((a_<<8)|b_); case 1:return x_; case 2:return y_;
        case 3:return u_; case 4:return s_; case 5:return pc_;
        case 8:is8=true;return static_cast<u16>(0xff00|a_);
        case 9:is8=true;return static_cast<u16>(0xff00|b_);
        case 0xa:is8=true;return static_cast<u16>((cc_<<8)|cc_);
        case 0xb:is8=true;return static_cast<u16>((dp_<<8)|dp_);
        default:return 0xffff;
    }
}
void M6809::setRegCode(u8 code,u16 value,bool source8){
    (void)source8;
    switch(code&0xf){case 0:a_=value>>8;b_=value&0xff;break;case 1:x_=value;break;case 2:y_=value;break;case 3:u_=value;break;case 4:s_=value;break;case 5:pc_=value;break;case 8:a_=value&0xff;break;case 9:b_=value&0xff;break;case 0xa:cc_=value&0xff;break;case 0xb:dp_=value&0xff;break;default:break;}
}

int M6809::executeUnaryMemory(u8 op,int mode){
    u16 ea=eaForMode(mode);u8 v=read8(ea);int cyc=(mode==1?6:mode==2?6+indexed_extra_:7);
    switch(op&0x0f){case 0x0:v=opNeg(v);write8(ea,v);break;case 0x3:v=opCom(v);write8(ea,v);break;case 0x4:v=opLsr(v);write8(ea,v);break;case 0x6:v=opRor(v);write8(ea,v);break;case 0x7:v=opAsr(v);write8(ea,v);break;case 0x8:v=opAsl(v);write8(ea,v);break;case 0x9:v=opRol(v);write8(ea,v);break;case 0xa:v=opDec(v);write8(ea,v);break;case 0xc:v=opInc(v);write8(ea,v);break;case 0xd:opTst(v);break;case 0xe:pc_=ea;return mode==1?3:mode==2?3+indexed_extra_:4;case 0xf:write8(ea,opClr());break;default:break;} return cyc;
}

int M6809::executeGroupA(u8 op,int mode){
    u8 sub=op&0x0f;u16 ea=0;const int nominal=mode==0?2:mode==1?4:mode==2?4:5;
    const auto cycles=[this,mode,nominal](int extra=0){return nominal+extra+(mode==2?indexed_extra_:0);};
    if(sub==3||sub==0xc||sub==0xe||sub==0xf){
        if(sub==3){u16 d=(a_<<8)|b_;u16 rhs=operand16ForMode(mode,ea);u16 r=opSub16(d,rhs);a_=r>>8;b_=r;return cycles(2);}
        if(sub==0xc){u16 rhs=operand16ForMode(mode,ea);(void)opSub16(x_,rhs);return cycles(1);}
        if(sub==0xe){u16 rhs=operand16ForMode(mode,ea);x_=rhs;cc_&=static_cast<u8>(~V);setNZ16(x_);return cycles(1);}
        if(sub==0xf){if(mode==0)return 1;ea=eaForMode(mode);write8(ea,x_>>8);write8(static_cast<u16>(ea+1),x_);cc_&=static_cast<u8>(~V);setNZ16(x_);return cycles(1);}
    }
    if(sub==0xd){if(mode==0){s8 rel=static_cast<s8>(fetch8());push16(s_,pc_);pc_=static_cast<u16>(pc_+rel);return 7;}ea=eaForMode(mode);push16(s_,pc_);pc_=ea;return mode==1?7:mode==2?7+indexed_extra_:8;}
    if(sub==7){if(mode==0)return 1;ea=eaForMode(mode);write8(ea,a_);cc_&=static_cast<u8>(~V);setNZ8(a_);return cycles();}
    u8 rhs=operand8ForMode(mode,ea);
    switch(sub){case 0x0:a_=opSub8(a_,rhs,0);break;case 0x1:(void)opSub8(a_,rhs,0);break;case 0x2:a_=opSub8(a_,rhs,(cc_&C)?1:0);break;case 0x4:a_&=rhs;cc_&=static_cast<u8>(~V);setNZ8(a_);break;case 0x5:{u8 r=a_&rhs;cc_&=static_cast<u8>(~V);setNZ8(r);break;}case 0x6:a_=rhs;cc_&=static_cast<u8>(~V);setNZ8(a_);break;case 0x8:a_^=rhs;cc_&=static_cast<u8>(~V);setNZ8(a_);break;case 0x9:a_=opAdd8(a_,rhs,(cc_&C)?1:0,true);break;case 0xa:a_|=rhs;cc_&=static_cast<u8>(~V);setNZ8(a_);break;case 0xb:a_=opAdd8(a_,rhs,0,true);break;default:break;}return cycles();
}

int M6809::executeGroupB(u8 op,int mode){
    u8 sub=op&0x0f;u16 ea=0;const int nominal=mode==0?2:mode==1?4:mode==2?4:5;
    const auto cycles=[this,mode,nominal](int extra=0){return nominal+extra+(mode==2?indexed_extra_:0);};
    if(sub==3||sub==0xc||sub==0xd||sub==0xe||sub==0xf){
        if(sub==3){u16 d=(a_<<8)|b_;u16 rhs=operand16ForMode(mode,ea);u16 r=opAdd16(d,rhs);a_=r>>8;b_=r;return cycles(2);}
        if(sub==0xc){u16 rhs=operand16ForMode(mode,ea);a_=rhs>>8;b_=rhs;cc_&=static_cast<u8>(~V);setNZ16(rhs);return cycles(1);}
        if(sub==0xd){if(mode==0)return 1;ea=eaForMode(mode);u16 d=(a_<<8)|b_;write8(ea,d>>8);write8(static_cast<u16>(ea+1),d);cc_&=static_cast<u8>(~V);setNZ16(d);return cycles(1);}
        if(sub==0xe){u16 rhs=operand16ForMode(mode,ea);u_=rhs;cc_&=static_cast<u8>(~V);setNZ16(u_);return cycles(1);}
        if(sub==0xf){if(mode==0)return 1;ea=eaForMode(mode);write8(ea,u_>>8);write8(static_cast<u16>(ea+1),u_);cc_&=static_cast<u8>(~V);setNZ16(u_);return cycles(1);}
    }
    if(sub==7){if(mode==0)return 1;ea=eaForMode(mode);write8(ea,b_);cc_&=static_cast<u8>(~V);setNZ8(b_);return cycles();}
    u8 rhs=operand8ForMode(mode,ea);
    switch(sub){case 0x0:b_=opSub8(b_,rhs,0);break;case 0x1:(void)opSub8(b_,rhs,0);break;case 0x2:b_=opSub8(b_,rhs,(cc_&C)?1:0);break;case 0x4:b_&=rhs;cc_&=static_cast<u8>(~V);setNZ8(b_);break;case 0x5:{u8 r=b_&rhs;cc_&=static_cast<u8>(~V);setNZ8(r);break;}case 0x6:b_=rhs;cc_&=static_cast<u8>(~V);setNZ8(b_);break;case 0x8:b_^=rhs;cc_&=static_cast<u8>(~V);setNZ8(b_);break;case 0x9:b_=opAdd8(b_,rhs,(cc_&C)?1:0,true);break;case 0xa:b_|=rhs;cc_&=static_cast<u8>(~V);setNZ8(b_);break;case 0xb:b_=opAdd8(b_,rhs,0,true);break;default:break;}return cycles();
}

int M6809::executePage10(u8 op){
    if((op&0xf0)==0x20){s16 rel=static_cast<s16>(fetch16());const bool take=branchCondition(op&0xf);if(take)pc_=static_cast<u16>(pc_+rel);return take?6:5;}
    if(op==0x3f){pushEntireState();pc_=read16(0xfff4);return 20;}
    int mode=(op>>4)&3;u8 sub=op&0x0f;u16 ea=0;const int nominal=mode==0?4:mode==1?6:mode==2?6:7;
    const auto cycles=[this,mode,nominal](){return nominal+(mode==2?indexed_extra_:0);};
    if((op&0xc0)==0x80 || (op&0xc0)==0xc0){
        u16 rhs;
        if(sub==3){rhs=operand16ForMode(mode,ea);u16 d=(a_<<8)|b_;(void)opSub16(d,rhs);return cycles();}
        if(sub==0xc){rhs=operand16ForMode(mode,ea);(void)opSub16(y_,rhs);return cycles();}
        if(sub==0xe){rhs=operand16ForMode(mode,ea); if((op&0xc0)==0xc0) s_=rhs; else y_=rhs; cc_&=static_cast<u8>(~V);setNZ16(rhs);return cycles();}
        if(sub==0xf){if(mode==0)return 1;ea=eaForMode(mode);u16 v=((op&0xc0)==0xc0)?s_:y_;write8(ea,v>>8);write8(static_cast<u16>(ea+1),v);cc_&=static_cast<u8>(~V);setNZ16(v);return cycles();}
    }
    ++unsupported_opcodes_; return 1;
}

int M6809::executePage11(u8 op){
    if(op==0x3f){pushEntireState();pc_=read16(0xfff2);return 20;}
    int mode=(op>>4)&3;u8 sub=op&0x0f;u16 ea=0;const int nominal=mode==0?4:mode==1?6:mode==2?6:7;
    const auto cycles=[this,mode,nominal](){return nominal+(mode==2?indexed_extra_:0);};
    if((op&0xc0)==0x80 && (sub==3||sub==0xc)){
        u16 rhs=operand16ForMode(mode,ea);if(sub==3)(void)opSub16(u_,rhs);else (void)opSub16(s_,rhs);return cycles();
    }
    ++unsupported_opcodes_; return 1;
}

int M6809::executePage0(u8 op){
    if(op<=0x0f && (op!=1&&op!=2&&op!=5&&op!=0xb))return executeUnaryMemory(op,1);
    if((op&0xf0)==0x60)return executeUnaryMemory(op,2);
    if((op&0xf0)==0x70)return executeUnaryMemory(op,3);
    if((op&0xc0)==0x80){int mode=(op>>4)&3;return executeGroupA(op,mode);}
    if((op&0xc0)==0xc0){int mode=(op>>4)&3;return executeGroupB(op,mode);}
    switch(op){
        case 0x10:return executePage10(fetch8());case 0x11:return executePage11(fetch8());case 0x12:return 2;
        case 0x13:sync_wait_=true;return 4;
        case 0x16:{s16 r=static_cast<s16>(fetch16());pc_=static_cast<u16>(pc_+r);return 5;}
        case 0x17:{s16 r=static_cast<s16>(fetch16());push16(s_,pc_);pc_=static_cast<u16>(pc_+r);return 9;}
        case 0x19:{unsigned adj=0;bool c=(cc_&C)!=0;if((a_&0x0f)>9||(cc_&H))adj|=0x06;if(a_>0x99||c||((a_&0xf0)>0x80&&(a_&0x0f)>9)){adj|=0x60;c=true;}unsigned r=a_+adj;a_=static_cast<u8>(r);cc_&=static_cast<u8>(~(N|Z|V|C));setNZ8(a_);if(c||r>0xff)cc_|=C;return 2;}
        case 0x1a:cc_|=fetch8();return 3;case 0x1c:cc_&=fetch8();return 3;
        case 0x1d:a_=(b_&0x80)?0xff:0x00;cc_&=static_cast<u8>(~(N|Z|V));setNZ16(static_cast<u16>((a_<<8)|b_));return 2;
        case 0x1e:case 0x1f:{
            u8 p=fetch8(); bool s8=false,d8=false;
            u16 sv=getRegCode(p>>4,s8);
            if(op==0x1e){
                // For EXG whose first operand is 16-bit, a mixed-width second
                // operand A/B/CC/DP reads as $FFxx (not duplicated CC/DP).
                u16 dv;
                if((p&0x80)==0 && ((p&0x0f)>=8)){
                    switch(p&0x0f){case 8:dv=static_cast<u16>(0xff00|a_);break;case 9:dv=static_cast<u16>(0xff00|b_);break;case 0xa:dv=static_cast<u16>(0xff00|cc_);break;case 0xb:dv=static_cast<u16>(0xff00|dp_);break;default:dv=0xffff;break;}
                    d8=true;
                }else dv=getRegCode(p&0xf,d8);
                setRegCode(p>>4,dv,d8); setRegCode(p&0xf,sv,s8); return 8;
            }
            setRegCode(p&0xf,sv,s8); return 6;
        }
        case 0x20:case 0x21:case 0x22:case 0x23:case 0x24:case 0x25:case 0x26:case 0x27:case 0x28:case 0x29:case 0x2a:case 0x2b:case 0x2c:case 0x2d:case 0x2e:case 0x2f:{s8 r=static_cast<s8>(fetch8());if(branchCondition(op&0xf))pc_=static_cast<u16>(pc_+r);return 3;}
        case 0x30:{u16 ea=indexedEA();x_=ea;cc_&=static_cast<u8>(~Z);if(!x_)cc_|=Z;return 4+indexed_extra_;}
        case 0x31:{u16 ea=indexedEA();y_=ea;cc_&=static_cast<u8>(~Z);if(!y_)cc_|=Z;return 4+indexed_extra_;}
        case 0x32:s_=indexedEA();return 4+indexed_extra_;case 0x33:u_=indexedEA();return 4+indexed_extra_;
        case 0x34:case 0x36:{u8 m=fetch8();u16& sp=(op==0x34)?s_:u_;int n=5;if(m&0x80){push16(sp,pc_);n+=2;}if(m&0x40){push16(sp,(op==0x34)?u_:s_);n+=2;}if(m&0x20){push16(sp,y_);n+=2;}if(m&0x10){push16(sp,x_);n+=2;}if(m&0x08){push8(sp,dp_);n++;}if(m&0x04){push8(sp,b_);n++;}if(m&0x02){push8(sp,a_);n++;}if(m&0x01){push8(sp,cc_);n++;}return n;}
        case 0x35:case 0x37:{u8 m=fetch8();u16& sp=(op==0x35)?s_:u_;int n=5;if(m&0x01){cc_=pull8(sp);n++;}if(m&0x02){a_=pull8(sp);n++;}if(m&0x04){b_=pull8(sp);n++;}if(m&0x08){dp_=pull8(sp);n++;}if(m&0x10){x_=pull16(sp);n+=2;}if(m&0x20){y_=pull16(sp);n+=2;}if(m&0x40){if(op==0x35)u_=pull16(sp);else s_=pull16(sp);n+=2;}if(m&0x80){pc_=pull16(sp);n+=2;}return n;}
        case 0x39:pc_=pull16(s_);return 5;case 0x3a:x_=static_cast<u16>(x_+b_);return 3;
        case 0x3b:{cc_=pull8(s_);if(cc_&E){a_=pull8(s_);b_=pull8(s_);dp_=pull8(s_);x_=pull16(s_);y_=pull16(s_);u_=pull16(s_);pc_=pull16(s_);return 15;}pc_=pull16(s_);return 6;}
        case 0x3c:{u8 m=fetch8();cc_&=m;pushEntireState();cwai_wait_=true;return 20;}
        case 0x3d:{u16 r=static_cast<u16>(a_)*b_;a_=r>>8;b_=r;cc_&=static_cast<u8>(~(Z|C));if(!r)cc_|=Z;if(r&0x80)cc_|=C;return 11;}
        case 0x3f:pushEntireState();cc_|=I|F;pc_=read16(0xfffa);return 19;
        case 0x40:a_=opNeg(a_);return 2;case 0x43:a_=opCom(a_);return 2;case 0x44:a_=opLsr(a_);return 2;case 0x46:a_=opRor(a_);return 2;case 0x47:a_=opAsr(a_);return 2;case 0x48:a_=opAsl(a_);return 2;case 0x49:a_=opRol(a_);return 2;case 0x4a:a_=opDec(a_);return 2;case 0x4c:a_=opInc(a_);return 2;case 0x4d:opTst(a_);return 2;case 0x4f:a_=opClr();return 2;
        case 0x50:b_=opNeg(b_);return 2;case 0x53:b_=opCom(b_);return 2;case 0x54:b_=opLsr(b_);return 2;case 0x56:b_=opRor(b_);return 2;case 0x57:b_=opAsr(b_);return 2;case 0x58:b_=opAsl(b_);return 2;case 0x59:b_=opRol(b_);return 2;case 0x5a:b_=opDec(b_);return 2;case 0x5c:b_=opInc(b_);return 2;case 0x5d:opTst(b_);return 2;case 0x5f:b_=opClr();return 2;
        default:++unsupported_opcodes_;return 1;
    }
}

int M6809::step(){
    int ic=serviceInterrupts();if(ic){total_cycles_+=ic;return ic;}
    if(sync_wait_||cwai_wait_){total_cycles_++;return 1;}
    indexed_extra_=0;u8 op=fetch8();int c=executePage0(op);if(c<1)c=1;total_cycles_+=static_cast<u64>(c);return c;
}

} // namespace board_pacmania
