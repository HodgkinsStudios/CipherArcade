// Created by Jacob Hodgkins
#include "M6809.h"
#include <algorithm>

namespace board_pacpal {

M6809::M6809(bool subCpu):bus_(0),sub_(subCpu),pc_(0),s_(0),u_(0),x_(0),y_(0),a_(0),b_(0),dp_(0),cc_(I|F),irq_line_(false),reset_line_(false),sync_waiting_(false),cwai_waiting_(false),cycles_(0),instructions_(0),illegal_opcodes_(0){}
u8 M6809::rd(u16 a){ return bus_?bus_->cpuRead(sub_,a):0xff; }
void M6809::wr(u16 a,u8 v){ if(bus_) bus_->cpuWrite(sub_,a,v); }
u8 M6809::f8(){u8 v=rd(pc_);pc_++;return v;}
u16 M6809::f16(){u16 h=f8();return u16((h<<8)|f8());}
u16 M6809::r16(u16 a){return u16((u16(rd(a))<<8)|rd(u16(a+1)));}
void M6809::w16(u16 a,u16 v){wr(a,u8(v>>8));wr(u16(a+1),u8(v));}
void M6809::push8(u16& sp,u8 v){sp--;wr(sp,v);} void M6809::push16(u16& sp,u16 v){push8(sp,u8(v));push8(sp,u8(v>>8));}
u8 M6809::pull8(u16& sp){u8 v=rd(sp);sp++;return v;} u16 M6809::pull16(u16& sp){u16 h=pull8(sp);return u16((h<<8)|pull8(sp));}

void M6809::reset(){dp_=0;cc_|=(I|F);irq_line_=false;sync_waiting_=false;cwai_waiting_=false;cycles_=instructions_=illegal_opcodes_=0;pc_=r16(0xfffe);}
void M6809::setResetLine(bool asserted){
 if(asserted && !reset_line_){
  reset_line_=true;sync_waiting_=false;cwai_waiting_=false;
 } else if(!asserted && reset_line_){
  // MC6809 hardware RESET does not define/clear the general registers.  It
  // clears DP, masks IRQ/FIRQ and reloads PC from FFFE/FFFF.  Preserve the
  // cycle counters here because the external scheduler uses absolute cycles.
  reset_line_=false;dp_=0;cc_|=(I|F);sync_waiting_=false;cwai_waiting_=false;pc_=r16(0xfffe);
 }
}

void M6809::setNZ8(u8 v){cc_&=~(N|Z);if(v&0x80)cc_|=N;if(v==0)cc_|=Z;}
void M6809::setNZ16(u16 v){cc_&=~(N|Z);if(v&0x8000)cc_|=N;if(v==0)cc_|=Z;}
u8 M6809::add8(u8 l,u8 r,bool carry){unsigned c=carry&& (cc_&C)?1:0;unsigned q=unsigned(l)+unsigned(r)+c;u8 v=u8(q);cc_&=~(H|N|Z|V|C);if(((l&0xf)+(r&0xf)+c)&0x10)cc_|=H;if(v&0x80)cc_|=N;if(!v)cc_|=Z;if((~(l^r)&(l^v)&0x80))cc_|=V;if(q&0x100)cc_|=C;return v;}
u8 M6809::sub8(u8 l,u8 r,bool carry){unsigned c=carry&&(cc_&C)?1:0;unsigned rr=unsigned(r)+c;unsigned q=unsigned(l)-rr;u8 v=u8(q);cc_&=~(N|Z|V|C);if(v&0x80)cc_|=N;if(!v)cc_|=Z;if(((l^r)&(l^v)&0x80))cc_|=V;if(unsigned(l)<rr)cc_|=C;return v;}
u16 M6809::add16(u16 l,u16 r){unsigned q=unsigned(l)+unsigned(r);u16 v=u16(q);cc_&=~(N|Z|V|C);if(v&0x8000)cc_|=N;if(!v)cc_|=Z;if((~(l^r)&(l^v)&0x8000))cc_|=V;if(q&0x10000)cc_|=C;return v;}
u16 M6809::sub16(u16 l,u16 r){unsigned q=unsigned(l)-unsigned(r);u16 v=u16(q);cc_&=~(N|Z|V|C);if(v&0x8000)cc_|=N;if(!v)cc_|=Z;if(((l^r)&(l^v)&0x8000))cc_|=V;if(l<r)cc_|=C;return v;}
u8 M6809::neg8(u8 v){u8 r=u8(0-v);cc_&=~(N|Z|V|C);if(r&0x80)cc_|=N;if(!r)cc_|=Z;if(v==0x80)cc_|=V;if(v)cc_|=C;return r;}
u8 M6809::com8(u8 v){v=~v;cc_&=~(N|Z|V);cc_|=C;setNZ8(v);return v;}
u8 M6809::lsr8(u8 v){u8 c=v&1;v>>=1;cc_&=~(N|Z|C|V);if(!v)cc_|=Z;if(c)cc_|=C;if(c)cc_|=V;return v;}
u8 M6809::ror8(u8 v){u8 oldc=(cc_&C)?0x80:0,c=v&1;v=u8((v>>1)|oldc);cc_&=~(N|Z|C|V);if(v&0x80)cc_|=N;if(!v)cc_|=Z;if(c)cc_|=C;if(((cc_&N)?1:0)^((cc_&C)?1:0))cc_|=V;return v;}
u8 M6809::asr8(u8 v){u8 c=v&1;v=u8((v>>1)|(v&0x80));cc_&=~(N|Z|C|V);if(v&0x80)cc_|=N;if(!v)cc_|=Z;if(c)cc_|=C;if(((cc_&N)?1:0)^((cc_&C)?1:0))cc_|=V;return v;}
u8 M6809::asl8(u8 v){u8 c=(v>>7)&1,r=u8(v<<1);cc_&=~(N|Z|V|C);if(r&0x80)cc_|=N;if(!r)cc_|=Z;if(c)cc_|=C;if(((r>>7)&1)^c)cc_|=V;return r;}
u8 M6809::rol8(u8 v){u8 c=(v>>7)&1,r=u8((v<<1)|((cc_&C)?1:0));cc_&=~(N|Z|V|C);if(r&0x80)cc_|=N;if(!r)cc_|=Z;if(c)cc_|=C;if(((r>>7)&1)^c)cc_|=V;return r;}
u8 M6809::dec8(u8 v){u8 r=u8(v-1);cc_&=~(N|Z|V);if(r&0x80)cc_|=N;if(!r)cc_|=Z;if(v==0x80)cc_|=V;return r;}
u8 M6809::inc8(u8 v){u8 r=u8(v+1);cc_&=~(N|Z|V);if(r&0x80)cc_|=N;if(!r)cc_|=Z;if(v==0x7f)cc_|=V;return r;}
void M6809::tst8(u8 v){cc_&=~(N|Z|V|C);if(v&0x80)cc_|=N;if(!v)cc_|=Z;}
u8 M6809::clr8(){cc_&=~(N|V|C);cc_|=Z;return 0;}

u16& M6809::indexReg(unsigned r){switch(r&3){default:case 0:return x_;case 1:return y_;case 2:return u_;case 3:return s_;}}
u16 M6809::direct(){return u16((u16(dp_)<<8)|f8());}u16 M6809::extended(){return f16();}
u16 M6809::indexed(int& extra){u8 p=f8();unsigned rr=(p>>5)&3;u16& r=indexReg(rr);extra=0;if(!(p&0x80)){int off=int(p&0x1f);if(off&0x10)off-=0x20;extra=1;return u16(r+off);}bool ind=(p&0x10)!=0;u8 mode=p&0x0f;u16 ea=0;switch(mode){case 0:ea=r;r++;extra=2;break;case 1:ea=r;r+=2;extra=3;break;case 2:r--;ea=r;extra=2;break;case 3:r-=2;ea=r;extra=3;break;case 4:ea=r;break;case 5:ea=u16(r+s8(b_));extra=1;break;case 6:ea=u16(r+s8(a_));extra=1;break;case 8:ea=u16(r+s8(f8()));extra=1;break;case 9:ea=u16(r+s16(f16()));extra=4;break;case 0xb:ea=u16(r+s16(D()));extra=4;break;case 0xc:{s8 o=s8(f8());ea=u16(pc_+o);extra=1;break;}case 0xd:{s16 o=s16(f16());ea=u16(pc_+o);extra=5;break;}case 0xf:if(!ind){ea=r;illegal_opcodes_++;break;}ea=f16();extra=2;break;default:ea=r;illegal_opcodes_++;break;}if(ind){ea=r16(ea);extra+=3;}return ea;}

bool M6809::cond(unsigned c) const {bool n=cc_&N,z=cc_&Z,v=cc_&V,cy=cc_&C;switch(c&0xf){case 0:return true;case 1:return false;case 2:return !(cy||z);case 3:return cy||z;case 4:return !cy;case 5:return cy;case 6:return !z;case 7:return z;case 8:return !v;case 9:return v;case 0xa:return !n;case 0xb:return n;case 0xc:return !(n^v);case 0xd:return n^v;case 0xe:return !(z||(n^v));case 0xf:return z||(n^v);}return false;}
int M6809::branch8(u8 op){s8 o=s8(f8());if(cond(op&0xf))pc_=u16(pc_+o);return 3;}
int M6809::longBranch(u8 op){s16 o=s16(f16());bool take=cond(op&0xf);if(take)pc_=u16(pc_+o);return take?6:5;}

int M6809::unaryMem(u8 op,u16 ea){const u8 subop=op&0xf;if(subop==0xe){pc_=ea;return 3;}u8 v=rd(ea);switch(subop){case 0:v=neg8(v);wr(ea,v);return 6;case 3:v=com8(v);wr(ea,v);return 6;case 4:v=lsr8(v);wr(ea,v);return 6;case 6:v=ror8(v);wr(ea,v);return 6;case 7:v=asr8(v);wr(ea,v);return 6;case 8:v=asl8(v);wr(ea,v);return 6;case 9:v=rol8(v);wr(ea,v);return 6;case 0xa:v=dec8(v);wr(ea,v);return 6;case 0xc:v=inc8(v);wr(ea,v);return 6;case 0xd:tst8(v);return 6;case 0xf:wr(ea,clr8());return 6;default:illegal_opcodes_++;return 2;}}
int M6809::unaryReg(u8 op,u8& r){switch(op&0xf){case 0:r=neg8(r);break;case 3:r=com8(r);break;case 4:r=lsr8(r);break;case 6:r=ror8(r);break;case 7:r=asr8(r);break;case 8:r=asl8(r);break;case 9:r=rol8(r);break;case 0xa:r=dec8(r);break;case 0xc:r=inc8(r);break;case 0xd:tst8(r);break;case 0xf:r=clr8();break;default:illegal_opcodes_++;break;}return 2;}

u16 M6809::reg16(unsigned c) const{switch(c){case 0:return D();case 1:return x_;case 2:return y_;case 3:return u_;case 4:return s_;case 5:return pc_;default:return 0xffff;}}
u8 M6809::reg8(unsigned c) const{switch(c){case 8:return a_;case 9:return b_;case 10:return cc_;case 11:return dp_;default:return 0xff;}}
void M6809::setReg16(unsigned c,u16 v){switch(c){case 0:setD(v);break;case 1:x_=v;break;case 2:y_=v;break;case 3:u_=v;break;case 4:s_=v;break;case 5:pc_=v;break;}}
void M6809::setReg8(unsigned c,u8 v){switch(c){case 8:a_=v;break;case 9:b_=v;break;case 10:cc_=v;break;case 11:dp_=v;break;}}

void M6809::softwareInterrupt(u16 vector,bool masks){cc_|=E;push16(s_,pc_);push16(s_,u_);push16(s_,y_);push16(s_,x_);push8(s_,dp_);push8(s_,b_);push8(s_,a_);push8(s_,cc_);if(masks)cc_|=(I|F);pc_=r16(vector);sync_waiting_=false;cwai_waiting_=false;}
int M6809::serviceIRQ(){int cost=19;if(cwai_waiting_){cost=9;cwai_waiting_=false;}else{cc_|=E;push16(s_,pc_);push16(s_,u_);push16(s_,y_);push16(s_,x_);push8(s_,dp_);push8(s_,b_);push8(s_,a_);push8(s_,cc_);}cc_|=I;pc_=r16(0xfff8);sync_waiting_=false;cycles_+=cost;return cost;}

int M6809::executePage10(u8 op){if(op>=0x21&&op<=0x2f)return longBranch(op);int ex=0;u16 ea=0,v=0,r=0;switch(op){case 0x3f:softwareInterrupt(0xfff4,false);return 20;
case 0x83:v=f16();r=sub16(D(),v);(void)r;return 5;case 0x8c:v=f16();r=sub16(y_,v);(void)r;return 5;case 0x8e:y_=f16();setNZ16(y_);cc_&=~V;return 4;
case 0x93:ea=direct();v=r16(ea);sub16(D(),v);return 7;case 0x9c:ea=direct();v=r16(ea);sub16(y_,v);return 7;case 0x9e:ea=direct();y_=r16(ea);setNZ16(y_);cc_&=~V;return 6;case 0x9f:ea=direct();w16(ea,y_);setNZ16(y_);cc_&=~V;return 6;
case 0xa3:ea=indexed(ex);v=r16(ea);sub16(D(),v);return 7+ex;case 0xac:ea=indexed(ex);v=r16(ea);sub16(y_,v);return 7+ex;case 0xae:ea=indexed(ex);y_=r16(ea);setNZ16(y_);cc_&=~V;return 6+ex;case 0xaf:ea=indexed(ex);w16(ea,y_);setNZ16(y_);cc_&=~V;return 6+ex;
case 0xb3:ea=extended();v=r16(ea);sub16(D(),v);return 8;case 0xbc:ea=extended();v=r16(ea);sub16(y_,v);return 8;case 0xbe:ea=extended();y_=r16(ea);setNZ16(y_);cc_&=~V;return 7;case 0xbf:ea=extended();w16(ea,y_);setNZ16(y_);cc_&=~V;return 7;
case 0xce:s_=f16();setNZ16(s_);cc_&=~V;return 4;case 0xde:ea=direct();s_=r16(ea);setNZ16(s_);cc_&=~V;return 6;case 0xdf:ea=direct();w16(ea,s_);setNZ16(s_);cc_&=~V;return 6;case 0xee:ea=indexed(ex);s_=r16(ea);setNZ16(s_);cc_&=~V;return 6+ex;case 0xef:ea=indexed(ex);w16(ea,s_);setNZ16(s_);cc_&=~V;return 6+ex;case 0xfe:ea=extended();s_=r16(ea);setNZ16(s_);cc_&=~V;return 7;case 0xff:ea=extended();w16(ea,s_);setNZ16(s_);cc_&=~V;return 7;default:illegal_opcodes_++;return 2;}}
int M6809::executePage11(u8 op){int ex=0;u16 ea=0,v=0;switch(op){case 0x3f:softwareInterrupt(0xfff2,false);return 20;case 0x83:v=f16();sub16(u_,v);return 5;case 0x8c:v=f16();sub16(s_,v);return 5;case 0x93:ea=direct();sub16(u_,r16(ea));return 7;case 0x9c:ea=direct();sub16(s_,r16(ea));return 7;case 0xa3:ea=indexed(ex);sub16(u_,r16(ea));return 7+ex;case 0xac:ea=indexed(ex);sub16(s_,r16(ea));return 7+ex;case 0xb3:ea=extended();sub16(u_,r16(ea));return 8;case 0xbc:ea=extended();sub16(s_,r16(ea));return 8;default:illegal_opcodes_++;return 2;}}

int M6809::executePage0(u8 op){int ex=0;u16 ea=0,w=0;u8 v=0;if(op<=0x0f){ea=direct();return unaryMem(op,ea)+0;}if(op==0x10)return executePage10(f8());if(op==0x11)return executePage11(f8());if(op==0x12)return 2;if(op==0x13){sync_waiting_=true;return 4;}if(op==0x16){s16 o=s16(f16());pc_=u16(pc_+o);return 5;}if(op==0x17){s16 o=s16(f16());push16(s_,pc_);pc_=u16(pc_+o);return 9;}if(op==0x19){unsigned lo=(a_&0x0f);unsigned adj=0;if(lo>9||(cc_&H))adj|=0x06;if(a_>0x99||(cc_&C)||((a_>0x89)&&lo>9))adj|=0x60;unsigned r=unsigned(a_)+adj;if(r&0x100)cc_|=C;a_=u8(r);setNZ8(a_);return 2;}if(op==0x1a){cc_|=f8();return 3;}if(op==0x1c){cc_&=f8();return 3;}if(op==0x1d){a_=(b_&0x80)?0xff:0;setNZ16(D());cc_&=~V;return 2;}if(op==0x1e||op==0x1f){u8 p=f8();unsigned s=(p>>4)&0xf,d=p&0xf;bool s16=s<8,d16=d<8;if(s16!=d16){illegal_opcodes_++;return 8;}if(op==0x1e){if(s16){u16 sv=reg16(s),dv=reg16(d);setReg16(s,dv);setReg16(d,sv);}else{u8 sv=reg8(s),dv=reg8(d);setReg8(s,dv);setReg8(d,sv);}return 8;}if(s16)setReg16(d,reg16(s));else setReg8(d,reg8(s));return 6;}
if(op>=0x20&&op<=0x2f)return branch8(op);
if(op>=0x30&&op<=0x33){ea=indexed(ex);switch(op){case 0x30:x_=ea;cc_=(cc_&~Z)|(x_?0:Z);break;case 0x31:y_=ea;cc_=(cc_&~Z)|(y_?0:Z);break;case 0x32:s_=ea;break;case 0x33:u_=ea;break;}return 4+ex;}
if(op>=0x34&&op<=0x37){u8 m=f8();bool pull=(op&1)!=0;bool useU=(op&2)!=0;u16& sp=useU?u_:s_;int n=0;if(!pull){if(m&0x80){push16(sp,pc_);n+=2;}if(m&0x40){push16(sp,useU?s_:u_);n+=2;}if(m&0x20){push16(sp,y_);n+=2;}if(m&0x10){push16(sp,x_);n+=2;}if(m&0x08){push8(sp,dp_);n++;}if(m&0x04){push8(sp,b_);n++;}if(m&0x02){push8(sp,a_);n++;}if(m&0x01){push8(sp,cc_);n++;}}else{if(m&0x01){cc_=pull8(sp);n++;}if(m&0x02){a_=pull8(sp);n++;}if(m&0x04){b_=pull8(sp);n++;}if(m&0x08){dp_=pull8(sp);n++;}if(m&0x10){x_=pull16(sp);n+=2;}if(m&0x20){y_=pull16(sp);n+=2;}if(m&0x40){if(useU)s_=pull16(sp);else u_=pull16(sp);n+=2;}if(m&0x80){pc_=pull16(sp);n+=2;}}return 5+n;}
if(op==0x39){pc_=pull16(s_);return 5;}if(op==0x3a){x_=u16(x_+b_);return 3;}if(op==0x3b){cc_=pull8(s_);int c=6;if(cc_&E){a_=pull8(s_);b_=pull8(s_);dp_=pull8(s_);x_=pull16(s_);y_=pull16(s_);u_=pull16(s_);c=15;}pc_=pull16(s_);return c;}if(op==0x3c){u8 mask=f8();cc_&=mask;cc_|=E;push16(s_,pc_);push16(s_,u_);push16(s_,y_);push16(s_,x_);push8(s_,dp_);push8(s_,b_);push8(s_,a_);push8(s_,cc_);sync_waiting_=true;cwai_waiting_=true;return 20;}if(op==0x3d){u16 r=u16(a_)*u16(b_);setD(r);cc_&=~(Z|C);if(!r)cc_|=Z;if(r&0x80)cc_|=C;return 11;}if(op==0x3f){softwareInterrupt(0xfffa,true);return 19;}
if((op&0xf0)==0x40)return unaryReg(op,a_);
if((op&0xf0)==0x50)return unaryReg(op,b_);
if((op&0xf0)==0x60){ea=indexed(ex);return unaryMem(op,ea)+ex;}
if((op&0xf0)==0x70){ea=extended();return unaryMem(op,ea)+1;}

unsigned hi=op&0xf0,lo=op&0x0f;bool groupA=(hi>=0x80&&hi<=0xb0),groupB=(hi>=0xc0);if(!(groupA||groupB)){illegal_opcodes_++;return 2;}int base=0;enum AM{IMM,DIR,IDX,EXT};AM am=(hi==0x80||hi==0xc0)?IMM:(hi==0x90||hi==0xd0)?DIR:(hi==0xa0||hi==0xe0)?IDX:EXT;auto ea8=[&]()->u16{if(am==DIR){base=2;return direct();}if(am==IDX){base=2;return indexed(ex);}if(am==EXT){base=3;return extended();}return 0;};auto val8=[&]()->u8{if(am==IMM){base=2;return f8();}u16 q=ea8();return rd(q);};auto val16=[&]()->u16{if(am==IMM){base=3;return f16();}u16 q=ea8();return r16(q);};
if(groupA){switch(lo){case 0x0:v=val8();a_=sub8(a_,v,false);return base+ex+((am==IMM)?0:2);case 0x1:v=val8();sub8(a_,v,false);return base+ex+((am==IMM)?0:2);case 0x2:v=val8();a_=sub8(a_,v,true);return base+ex+((am==IMM)?0:2);case 0x3:w=val16();setD(sub16(D(),w));return (am==IMM)?(base+1):(base+ex+4);case 0x4:v=val8();a_&=v;setNZ8(a_);cc_&=~V;return base+ex+((am==IMM)?0:2);case 0x5:v=val8();v=a_&v;setNZ8(v);cc_&=~V;return base+ex+((am==IMM)?0:2);case 0x6:v=val8();a_=v;setNZ8(a_);cc_&=~V;return base+ex+((am==IMM)?0:2);case 0x7:if(am==IMM){illegal_opcodes_++;return 2;}ea=ea8();wr(ea,a_);setNZ8(a_);cc_&=~V;return base+ex+2;case 0x8:v=val8();a_^=v;setNZ8(a_);cc_&=~V;return base+ex+((am==IMM)?0:2);case 0x9:v=val8();a_=add8(a_,v,true);return base+ex+((am==IMM)?0:2);case 0xa:v=val8();a_|=v;setNZ8(a_);cc_&=~V;return base+ex+((am==IMM)?0:2);case 0xb:v=val8();a_=add8(a_,v,false);return base+ex+((am==IMM)?0:2);case 0xc:w=val16();sub16(x_,w);return (am==IMM)?(base+1):(base+ex+4);case 0xd:if(am==IMM){s8 o=s8(f8());push16(s_,pc_);pc_=u16(pc_+o);return 7;}ea=ea8();push16(s_,pc_);pc_=ea;return base+ex+5;case 0xe:w=val16();x_=w;setNZ16(x_);cc_&=~V;return (am==IMM)?base:(base+ex+3);case 0xf:if(am==IMM){illegal_opcodes_++;return 2;}ea=ea8();w16(ea,x_);setNZ16(x_);cc_&=~V;return base+ex+3;}}
else{switch(lo){case 0x0:v=val8();b_=sub8(b_,v,false);return base+ex+((am==IMM)?0:2);case 0x1:v=val8();sub8(b_,v,false);return base+ex+((am==IMM)?0:2);case 0x2:v=val8();b_=sub8(b_,v,true);return base+ex+((am==IMM)?0:2);case 0x3:w=val16();setD(add16(D(),w));return (am==IMM)?(base+1):(base+ex+4);case 0x4:v=val8();b_&=v;setNZ8(b_);cc_&=~V;return base+ex+((am==IMM)?0:2);case 0x5:v=val8();v=b_&v;setNZ8(v);cc_&=~V;return base+ex+((am==IMM)?0:2);case 0x6:v=val8();b_=v;setNZ8(b_);cc_&=~V;return base+ex+((am==IMM)?0:2);case 0x7:if(am==IMM){illegal_opcodes_++;return 2;}ea=ea8();wr(ea,b_);setNZ8(b_);cc_&=~V;return base+ex+2;case 0x8:v=val8();b_^=v;setNZ8(b_);cc_&=~V;return base+ex+((am==IMM)?0:2);case 0x9:v=val8();b_=add8(b_,v,true);return base+ex+((am==IMM)?0:2);case 0xa:v=val8();b_|=v;setNZ8(b_);cc_&=~V;return base+ex+((am==IMM)?0:2);case 0xb:v=val8();b_=add8(b_,v,false);return base+ex+((am==IMM)?0:2);case 0xc:w=val16();setD(w);setNZ16(D());cc_&=~V;return (am==IMM)?base:(base+ex+3);case 0xd:if(am==IMM){illegal_opcodes_++;return 2;}ea=ea8();w16(ea,D());setNZ16(D());cc_&=~V;return base+ex+3;case 0xe:w=val16();u_=w;setNZ16(u_);cc_&=~V;return (am==IMM)?base:(base+ex+3);case 0xf:if(am==IMM){illegal_opcodes_++;return 2;}ea=ea8();w16(ea,u_);setNZ16(u_);cc_&=~V;return base+ex+3;}}
illegal_opcodes_++;return 2;}

int M6809::step(){if(reset_line_){cycles_++;return 1;}if(irq_line_ && !(cc_&I)){int c=serviceIRQ();instructions_++;return c;}if(sync_waiting_){if(irq_line_ && !cwai_waiting_)sync_waiting_=false;cycles_++;return 1;}u8 op=f8();int c=executePage0(op);cycles_+=c;instructions_++;return c;}
int M6809::runCycles(int budget){int used=0;while(used<budget){int c=step();used+=c;}return used;}
M6809State M6809::captureState()const{M6809State s={pc_,s_,u_,x_,y_,a_,b_,dp_,cc_,cycles_,irq_line_,reset_line_,sync_waiting_,cwai_waiting_,instructions_,illegal_opcodes_};return s;}
void M6809::restoreState(const M6809State& q){pc_=q.pc;s_=q.s;u_=q.u;x_=q.x;y_=q.y;a_=q.a;b_=q.b;dp_=q.dp;cc_=q.cc;cycles_=q.cycles;irq_line_=q.irqLine;reset_line_=q.resetLine;sync_waiting_=q.syncWaiting;cwai_waiting_=q.cwaiWaiting;instructions_=q.instructions;illegal_opcodes_=q.illegalOpcodes;}

} // namespace board_pacpal
