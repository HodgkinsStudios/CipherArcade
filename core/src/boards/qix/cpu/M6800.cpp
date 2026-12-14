#include "M6800.h"
namespace board_qix{
namespace {
// Motorola 6800/6802 documented instruction timing in E-clock cycles.
// Zero marks an illegal opcode; those retain the core's conservative fallback.
static const unsigned char kM6800Cycles[256] = {
 0,2,0,0,0,0,2,2,4,4,2,2,2,2,2,2,
 2,2,0,0,0,0,2,2,0,2,0,2,0,0,0,0,
 4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,
 4,4,4,4,4,4,4,4,0,5,0,10,0,0,9,12,
 2,0,0,2,2,0,2,2,2,2,2,0,2,2,0,2,
 2,0,0,2,2,0,2,2,2,2,2,0,2,2,0,2,
 7,0,0,7,7,0,7,7,7,7,7,0,7,7,4,7,
 6,0,0,6,6,0,6,6,6,6,6,0,6,6,3,6,
 2,2,2,0,2,2,2,3,2,2,2,2,3,8,3,4,
 3,3,3,0,3,3,3,4,3,3,3,3,4,6,4,5,
 5,5,5,0,5,5,5,6,5,5,5,5,6,8,6,7,
 4,4,4,0,4,4,4,5,4,4,4,4,5,9,5,6,
 2,2,2,0,2,2,2,3,2,2,2,2,0,0,3,4,
 3,3,3,0,3,3,3,4,3,3,3,3,0,0,4,5,
 5,5,5,0,5,5,5,6,5,5,5,5,0,0,6,7,
 4,4,4,0,4,4,4,5,4,4,4,4,0,0,5,6
};
}
M6800::M6800():a_(0),b_(0),cc_(0xc0|I),x_(0),sp_(0),pc_(0),cycles_(0),unsupported_opcodes_(0),irq_(0),nmi_(0),wai_(0),irq_inhibit_(0){unsupported_hist_.fill(0);}
void M6800::connect(Read r,Write w){rd_=r;wr_=w;}void M6800::reset(){a_=b_=0;cc_=u8(0xc0|I);x_=0;sp_=0;irq_=nmi_=wai_=false;irq_inhibit_=0;pc_=r16(0xfffe);cycles_=0;unsupported_opcodes_=0;unsupported_hist_.fill(0);}
void M6800::nz(u8 v){cc_&=~(N|Z);if(v&0x80)cc_|=N;if(!v)cc_|=Z;}void M6800::nz16(u16 v){cc_&=~(N|Z);if(v&0x8000)cc_|=N;if(!v)cc_|=Z;}
u8 M6800::add(u8 p,u8 q,bool ci){unsigned c=ci&&(cc_&C);unsigned r=p+q+c;u8 v=u8(r);cc_&=~(H|N|Z|V|C);if(((p&15)+(q&15)+c)&16)cc_|=H;if(v&128)cc_|=N;if(!v)cc_|=Z;if((~(p^q)&(p^v)&128))cc_|=V;if(r&256)cc_|=C;return v;}
u8 M6800::sub(u8 p,u8 q,bool ci){unsigned c=ci&&(cc_&C);unsigned r=unsigned(p)-q-c;u8 v=u8(r);cc_&=~(N|Z|V|C);if(v&128)cc_|=N;if(!v)cc_|=Z;if(((p^q)&(p^v)&128))cc_|=V;if(r&256)cc_|=C;return v;}
u16 M6800::sub16(u16 p,u16 q){unsigned r=unsigned(p)-q;u16 v=u16(r);cc_&=~(N|Z|V|C);if(v&0x8000)cc_|=N;if(!v)cc_|=Z;if(((p^q)&(p^v)&0x8000))cc_|=V;if(r&0x10000)cc_|=C;return v;}
void M6800::cmpx(u16 q){
    // MC6800/6802 CMPX is not a generic 16-bit SUB: C is unaffected and
    // N/V come from the high-byte subtraction, while Z tests the full word.
    const u8 xh=u8(x_>>8), qh=u8(q>>8); const u8 rh=u8(unsigned(xh)-qh);
    cc_&=~(N|Z|V);
    if(rh&0x80)cc_|=N;
    if(((xh^qh)&(xh^rh)&0x80)!=0)cc_|=V;
    if(u16(x_-q)==0)cc_|=Z;
}
u8 M6800::unary(u8 op,u8 v,bool& write){write=true;u8 o=v;switch(op&15){case 0:o=u8(0-v);cc_&=~(N|Z|V|C);nz(o);if(v==0x80)cc_|=V;if(v)cc_|=C;break;case 3:o=~v;cc_&=~(N|Z|V);cc_|=C;nz(o);break;case 4:o=v>>1;cc_&=~(N|Z|V|C);if(v&1)cc_|=C;if(!o)cc_|=Z;if(cc_&C)cc_|=V;break;case 6:{u8 oldc=cc_&C?128:0;o=(v>>1)|oldc;cc_&=~(N|Z|V|C);if(v&1)cc_|=C;nz(o);if(bool(cc_&N)!=bool(cc_&C))cc_|=V;}break;case 7:o=(v>>1)|(v&128);cc_&=~(N|Z|V|C);if(v&1)cc_|=C;nz(o);if(bool(cc_&N)!=bool(cc_&C))cc_|=V;break;case 8:o=u8(v<<1);cc_&=~(N|Z|V|C);if(v&128)cc_|=C;nz(o);if(bool(cc_&N)!=bool(cc_&C))cc_|=V;break;case 9:{u8 oldc=cc_&C?1:0;o=u8((v<<1)|oldc);cc_&=~(N|Z|V|C);if(v&128)cc_|=C;nz(o);if(bool(cc_&N)!=bool(cc_&C))cc_|=V;}break;case 10:o=u8(v-1);cc_&=~(N|Z|V);nz(o);if(v==0x80)cc_|=V;break;case 12:o=u8(v+1);cc_&=~(N|Z|V);nz(o);if(v==0x7f)cc_|=V;break;case 13:write=false;cc_&=~(N|Z|V|C);nz(v);break;case 15:o=0;cc_&=~(N|Z|V|C);cc_|=Z;break;default:write=false;markUnsupported(op);break;}return o;}
bool M6800::cond(int n)const{bool c=cc_&C,z=cc_&Z,v=cc_&V,nn=cc_&N;switch(n&15){case 0:return true;case 1:return false;case 2:return !(c||z);case 3:return c||z;case 4:return !c;case 5:return c;case 6:return !z;case 7:return z;case 8:return !v;case 9:return v;case 10:return !nn;case 11:return nn;case 12:return nn==v;case 13:return nn!=v;case 14:return !z&&(nn==v);default:return z||(nn!=v);}}
void M6800::stackAll(){push16(pc_);push16(x_);push(a_);push(b_);push(cc_);}void M6800::interrupt(u16 vec){if(!wai_)stackAll();wai_=false;cc_|=I;pc_=r16(vec);}
int M6800::step(){bool inhibit_irq=irq_inhibit_>0;if(irq_inhibit_>0)--irq_inhibit_;if(nmi_){nmi_=false;const bool was_wai=wai_;interrupt(0xfffc);const int c=was_wai?4:12;cycles_+=c;return c;}if(!inhibit_irq&&irq_&&!(cc_&I)){const bool was_wai=wai_;interrupt(0xfff8);const int c=was_wai?4:12;cycles_+=c;return c;}if(wai_){cycles_++;return 1;}u8 op=f8();int cyc=2;u16 ea=0;u8 q=0;bool wr=false;
 if(op>=0x20&&op<=0x2f){s8 d=s8(f8());if(cond(op&15))pc_=u16(pc_+d);cyc=4;goto done;}
 if(op>=0x40&&op<=0x4f){a_=unary(op,a_,wr);cyc=2;goto done;}if(op>=0x50&&op<=0x5f){b_=unary(op,b_,wr);cyc=2;goto done;}
 if(op>=0x60&&op<=0x6f){ea=u16(x_+f8());if((op&15)==14)pc_=ea;else{q=unary(op,r8(ea),wr);if(wr)w8(ea,q);}cyc=7;goto done;}if(op>=0x70&&op<=0x7f){ea=f16();if((op&15)==14)pc_=ea;else{q=unary(op,r8(ea),wr);if(wr)w8(ea,q);}cyc=6;goto done;}
 switch(op){case 0x01:cyc=2;break;case 0x06:{bool was_i=cc_&I;cc_=a_;if(was_i&&!(cc_&I))irq_inhibit_=1;cyc=2;}break;case 0x07:a_=cc_;cyc=2;break;case 0x08:x_++;cc_&=~Z;if(!x_)cc_|=Z;cyc=4;break;case 0x09:x_--;cc_&=~Z;if(!x_)cc_|=Z;cyc=4;break;case 0x0a:cc_&=~V;break;case 0x0b:cc_|=V;break;case 0x0c:cc_&=~C;break;case 0x0d:cc_|=C;break;case 0x0e:{bool was_i=cc_&I;cc_&=~I;if(was_i)irq_inhibit_=1;}break;case 0x0f:cc_|=I;break;
 case 0x10:a_=sub(a_,b_,false);cyc=2;break;case 0x11:sub(a_,b_,false);cyc=2;break;case 0x16:b_=a_;cc_&=~(N|Z|V);nz(b_);break;case 0x17:a_=b_;cc_&=~(N|Z|V);nz(a_);break;case 0x19:{u8 msn=a_&0xf0,lsn=a_&0x0f;unsigned cf=0;if(lsn>9||(cc_&H))cf|=0x06;if(msn>0x80&&lsn>9)cf|=0x60;if(msn>0x90||(cc_&C))cf|=0x60;unsigned t=unsigned(a_)+cf;cc_&=~(N|Z|V);if(u8(t)&0x80)cc_|=N;if(!u8(t))cc_|=Z;if(t&0x100)cc_|=C;a_=u8(t);}break;case 0x1b:a_=add(a_,b_,false);break;
 case 0x30:x_=u16(sp_+1);cyc=4;break;case 0x31:sp_++;cyc=4;break;case 0x32:a_=pull();cyc=4;break;case 0x33:b_=pull();cyc=4;break;case 0x34:sp_--;cyc=4;break;case 0x35:sp_=u16(x_-1);cyc=4;break;case 0x36:push(a_);cyc=4;break;case 0x37:push(b_);cyc=4;break;case 0x39:pc_=pull16();cyc=5;break;case 0x3b:cc_=pull();b_=pull();a_=pull();x_=pull16();pc_=pull16();cyc=10;break;case 0x3e:stackAll();wai_=true;cyc=9;break;case 0x3f:stackAll();cc_|=I;pc_=r16(0xfffa);cyc=12;break;
 default:{if(op<0x80){markUnsupported(op);cyc=2;break;}int hi=op>>4,lo=op&15,mode=hi&3;bool gb=hi>=12,imm=mode==0;auto addr=[&](){if(mode==1)return u16(f8());if(mode==2)return u16(x_+f8());return f16();};auto get8=[&](){if(imm)return f8();ea=addr();return r8(ea);};auto get16=[&](){if(imm)return f16();ea=addr();return r16(ea);};
 if(!gb){switch(lo){case 0:a_=sub(a_,get8(),false);break;case 1:sub(a_,get8(),false);break;case 2:a_=sub(a_,get8(),true);break;case 4:a_&=get8();cc_&=~(N|Z|V);nz(a_);break;case 5:{u8 t=a_&get8();cc_&=~(N|Z|V);nz(t);}break;case 6:a_=get8();cc_&=~(N|Z|V);nz(a_);break;case 7:if(!imm){ea=addr();w8(ea,a_);cc_&=~(N|Z|V);nz(a_);}break;case 8:a_^=get8();cc_&=~(N|Z|V);nz(a_);break;case 9:a_=add(a_,get8(),true);break;case 10:a_|=get8();cc_&=~(N|Z|V);nz(a_);break;case 11:a_=add(a_,get8(),false);break;case 12:cmpx(get16());break;case 13:if(imm){s8 d=s8(f8());push16(pc_);pc_=u16(pc_+d);}else{ea=addr();push16(pc_);pc_=ea;}break;case 14:sp_=get16();cc_&=~(N|Z|V);nz16(sp_);break;case 15:if(!imm){ea=addr();w8(ea,sp_>>8);w8(u16(ea+1),u8(sp_));cc_&=~(N|Z|V);nz16(sp_);}else markUnsupported(op);break;default:markUnsupported(op);break;}}
 else{switch(lo){case 0:b_=sub(b_,get8(),false);break;case 1:sub(b_,get8(),false);break;case 2:b_=sub(b_,get8(),true);break;case 4:b_&=get8();cc_&=~(N|Z|V);nz(b_);break;case 5:{u8 t=b_&get8();cc_&=~(N|Z|V);nz(t);}break;case 6:b_=get8();cc_&=~(N|Z|V);nz(b_);break;case 7:if(!imm){ea=addr();w8(ea,b_);cc_&=~(N|Z|V);nz(b_);}break;case 8:b_^=get8();cc_&=~(N|Z|V);nz(b_);break;case 9:b_=add(b_,get8(),true);break;case 10:b_|=get8();cc_&=~(N|Z|V);nz(b_);break;case 11:b_=add(b_,get8(),false);break;case 14:x_=get16();cc_&=~(N|Z|V);nz16(x_);break;case 15:if(!imm){ea=addr();w8(ea,x_>>8);w8(u16(ea+1),u8(x_));cc_&=~(N|Z|V);nz16(x_);}else markUnsupported(op);break;default:markUnsupported(op);break;}}
 if(lo==13)cyc=imm?8:(mode==1?6:(mode==2?8:9));else{cyc=imm?2:(mode==1?3:(mode==2?4:4));if(lo==12||lo>=14)cyc+=2;}}
 }
done:if(kM6800Cycles[op])cyc=kM6800Cycles[op];cycles_+=cyc;return cyc;}
}
