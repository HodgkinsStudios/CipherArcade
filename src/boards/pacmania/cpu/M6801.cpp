#include "M6801.h"
namespace board_pacmania {
static const u8 kHd63701Cycles[256] = {
/*0*/4,1,4,4,1,1,1,1,1,1,1,1,1,1,1,1,
/*1*/1,1,4,4,4,4,1,1,2,2,4,1,4,4,4,4,
/*2*/3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,
/*3*/1,1,3,3,1,1,4,4,4,5,1,10,5,7,9,12,
/*4*/1,4,4,1,1,4,1,1,1,1,1,4,1,1,4,1,
/*5*/1,4,4,1,1,4,1,1,1,1,1,4,1,1,4,1,
/*6*/6,7,7,6,6,7,6,6,6,6,6,5,6,4,3,5,
/*7*/6,6,6,6,6,6,6,6,6,6,6,4,6,4,3,5,
/*8*/2,2,2,3,2,2,2,4,2,2,2,2,3,5,3,4,
/*9*/3,3,3,4,3,3,3,3,3,3,3,3,4,5,4,4,
/*A*/4,4,4,5,4,4,4,4,4,4,4,4,5,5,5,5,
/*B*/4,4,4,5,4,4,4,4,4,4,4,4,5,6,5,5,
/*C*/2,2,2,3,2,2,2,4,2,2,2,2,3,4,3,4,
/*D*/3,3,3,4,3,3,3,3,3,3,3,3,4,4,4,4,
/*E*/4,4,4,5,4,4,4,4,4,4,4,4,5,5,5,5,
/*F*/4,4,4,5,4,4,4,4,4,4,4,4,5,5,5,5
};

M6801::M6801():bus_context_(0),read_cb_(0),write_cb_(0),a_(0),b_(0),cc_(I),x_(0),sp_(0),pc_(0),irq_(false),internal_irq_(false),nmi_(false),wai_(false),sleep_(false),irq_defer_(false),internal_irq_vector_(0xfff4),cycles_(0),unsupported_opcodes_(0){}
void M6801::reset(){a_=b_=0;cc_=I;x_=sp_=0;irq_=internal_irq_=nmi_=wai_=sleep_=irq_defer_=false;internal_irq_vector_=0xfff4;cycles_=unsupported_opcodes_=0;pc_=r16(0xfffe);}
void M6801::nz8(u8 v){cc_&=static_cast<u8>(~(N|Z));if(!v)cc_|=Z;if(v&0x80)cc_|=N;}
void M6801::nz16(u16 v){cc_&=static_cast<u8>(~(N|Z));if(!v)cc_|=Z;if(v&0x8000)cc_|=N;}
u8 M6801::add8(u8 a,u8 b,u8 c){unsigned r=a+b+c;u8 o=r;cc_&=static_cast<u8>(~(N|Z|V|C|H));nz8(o);if((~(a^b)&(a^o)&0x80))cc_|=V;if(r&0x100)cc_|=C;if(((a&15)+(b&15)+c)&0x10)cc_|=H;return o;}
u8 M6801::sub8(u8 a,u8 b,u8 c){unsigned sb=b+c;u8 o=static_cast<u8>(a-sb);cc_&=static_cast<u8>(~(N|Z|V|C));nz8(o);if(((a^b)&(a^o)&0x80))cc_|=V;if(a<sb)cc_|=C;return o;}
u16 M6801::add16(u16 a,u16 b){unsigned r=a+b;u16 o=r;cc_&=static_cast<u8>(~(N|Z|V|C));nz16(o);if((~(a^b)&(a^o)&0x8000))cc_|=V;if(r&0x10000)cc_|=C;return o;}
u16 M6801::sub16(u16 a,u16 b){u16 o=static_cast<u16>(a-b);cc_&=static_cast<u8>(~(N|Z|V|C));nz16(o);if(((a^b)&(a^o)&0x8000))cc_|=V;if(a<b)cc_|=C;return o;}
void M6801::pushAll(){p16(pc_);p16(x_);p8(a_);p8(b_);p8(cc_);}
int M6801::service(){
    // HD63701 SLP is not WAI: an asserted interrupt request wakes SLP even
    // when IRQ is masked, and an accepted interrupt performs the normal
    // register stack. WAI has already stacked the state and therefore uses
    // the four-cycle vector-entry path instead of the normal twelve-cycle
    // interrupt entry.
    if(nmi_){
        nmi_=false;
        sleep_=false;
        const bool fromWai=wai_;
        if(!fromWai) pushAll();
        wai_=false;
        cc_|=I;
        pc_=r16(0xfffc);
        return fromWai?4:12;
    }
    // IRQ1 has priority over the on-chip timer/SCI sources.  MAME's
    // check_irq_lines() also does not fall through to IRQ2 sources while an
    // external IRQ1 request is asserted, even when I masks it.
    if(irq_){
        sleep_=false;
        if(!(cc_&I)){const bool fromWai=wai_;if(!fromWai)pushAll();wai_=false;cc_|=I;pc_=r16(0xfff8);return fromWai?4:12;}
        return 0;
    }
    if(internal_irq_){
        sleep_=false;
        if(!(cc_&I)){const bool fromWai=wai_;if(!fromWai)pushAll();wai_=false;cc_|=I;pc_=r16(internal_irq_vector_);return fromWai?4:12;}
    }
    return 0;
}
u16 M6801::ea(int mode){if(mode==1)return f8();if(mode==2)return static_cast<u16>(x_+f8());return f16();}
u8 M6801::opd8(int mode,u16& a){if(mode==0)return f8();a=ea(mode);return r8(a);}u16 M6801::opd16(int mode,u16& a){if(mode==0)return f16();a=ea(mode);return r16(a);}
bool M6801::cond(u8 n)const{bool c=cc_&C,z=cc_&Z,v=cc_&V,nn=cc_&N;switch(n&15){case 0:return true;case 1:return false;case 2:return !c&&!z;case 3:return c||z;case 4:return !c;case 5:return c;case 6:return !z;case 7:return z;case 8:return !v;case 9:return v;case 10:return !nn;case 11:return nn;case 12:return nn==v;case 13:return nn!=v;case 14:return !z&&(nn==v);default:return z||(nn!=v);}}
u8 M6801::unary(u8 op,u8 v,bool& store){store=true;u8 r=v,c0;switch(op&15){case 0:r=static_cast<u8>(0-v);cc_&=static_cast<u8>(~(N|Z|V|C));nz8(r);if(v==0x80)cc_|=V;if(v)cc_|=C;break;case 3:r=~v;cc_&=static_cast<u8>(~(N|Z|V));nz8(r);cc_|=C;break;case 4:c0=v&1;r=v>>1;cc_&=static_cast<u8>(~(N|Z|V|C));if(!r)cc_|=Z;if(c0)cc_|=C|V;break;case 6:c0=v&1;r=static_cast<u8>((v>>1)|((cc_&C)?0x80:0));cc_&=static_cast<u8>(~(N|Z|V|C));nz8(r);if(c0)cc_|=C;if((((cc_&N)!=0)?1:0)^c0)cc_|=V;break;case 7:c0=v&1;r=static_cast<u8>((v>>1)|(v&0x80));cc_&=static_cast<u8>(~(N|Z|V|C));nz8(r);if(c0)cc_|=C;if((((cc_&N)!=0)?1:0)^c0)cc_|=V;break;case 8:c0=(v>>7)&1;r=v<<1;cc_&=static_cast<u8>(~(N|Z|V|C));nz8(r);if(c0)cc_|=C;if((((cc_&N)!=0)?1:0)^c0)cc_|=V;break;case 9:c0=(v>>7)&1;r=static_cast<u8>((v<<1)|((cc_&C)?1:0));cc_&=static_cast<u8>(~(N|Z|V|C));nz8(r);if(c0)cc_|=C;if((((cc_&N)!=0)?1:0)^c0)cc_|=V;break;case 10:r=v-1;cc_&=static_cast<u8>(~(N|Z|V));nz8(r);if(v==0x80)cc_|=V;break;case 12:r=v+1;cc_&=static_cast<u8>(~(N|Z|V));nz8(r);if(v==0x7f)cc_|=V;break;case 13:store=false;cc_&=static_cast<u8>(~(N|Z|V));nz8(v);break;case 15:r=0;cc_&=static_cast<u8>(~(N|V|C));cc_|=Z;break;default:store=false;break;}return r;}
int M6801::groupA(u8 op,int mode){u8 s=op&15;u16 ad=0;int cy=mode==0?2:mode==1?3:mode==2?4:4;if(s==3){u16 d=(a_<<8)|b_;u16 q=opd16(mode,ad);u16 r=sub16(d,q);a_=r>>8;b_=r;return cy+2;}if(s==12){u16 q=opd16(mode,ad);(void)sub16(x_,q);return cy+1;}if(s==14){u16 q=opd16(mode,ad);sp_=q;cc_&=static_cast<u8>(~V);nz16(q);return cy+1;}if(s==15){if(mode==0)return 1;ad=ea(mode);w8(ad,sp_>>8);w8(ad+1,sp_);cc_&=static_cast<u8>(~V);nz16(sp_);return cy+1;}if(s==13){if(mode==0){s8 r=static_cast<s8>(f8());p16(pc_);pc_=static_cast<u16>(pc_+r);return 6;}ad=ea(mode);p16(pc_);pc_=ad;return cy+3;}if(s==7){if(mode==0)return 1;ad=ea(mode);w8(ad,a_);cc_&=static_cast<u8>(~V);nz8(a_);return cy;}u8 q=opd8(mode,ad);switch(s){case 0:a_=sub8(a_,q,0);break;case 1:(void)sub8(a_,q,0);break;case 2:a_=sub8(a_,q,(cc_&C)?1:0);break;case 4:a_&=q;cc_&=static_cast<u8>(~V);nz8(a_);break;case 5:{u8 z=a_&q;cc_&=static_cast<u8>(~V);nz8(z);break;}case 6:a_=q;cc_&=static_cast<u8>(~V);nz8(a_);break;case 8:a_^=q;cc_&=static_cast<u8>(~V);nz8(a_);break;case 9:a_=add8(a_,q,(cc_&C)?1:0);break;case 10:a_|=q;cc_&=static_cast<u8>(~V);nz8(a_);break;case 11:a_=add8(a_,q,0);break;}return cy;}
int M6801::groupB(u8 op,int mode){u8 s=op&15;u16 ad=0;int cy=mode==0?2:mode==1?3:mode==2?4:4;if(s==3){u16 d=(a_<<8)|b_;u16 q=opd16(mode,ad);u16 r=add16(d,q);a_=r>>8;b_=r;return cy+2;}if(s==12){u16 q=opd16(mode,ad);a_=q>>8;b_=q;cc_&=static_cast<u8>(~V);nz16(q);return cy+1;}if(s==13){if(mode==0)return 1;ad=ea(mode);u16 d=(a_<<8)|b_;w8(ad,d>>8);w8(ad+1,d);cc_&=static_cast<u8>(~V);nz16(d);return cy+1;}if(s==14){u16 q=opd16(mode,ad);x_=q;cc_&=static_cast<u8>(~V);nz16(q);return cy+1;}if(s==15){if(mode==0)return 1;ad=ea(mode);w8(ad,x_>>8);w8(ad+1,x_);cc_&=static_cast<u8>(~V);nz16(x_);return cy+1;}if(s==7){if(mode==0)return 1;ad=ea(mode);w8(ad,b_);cc_&=static_cast<u8>(~V);nz8(b_);return cy;}u8 q=opd8(mode,ad);switch(s){case 0:b_=sub8(b_,q,0);break;case 1:(void)sub8(b_,q,0);break;case 2:b_=sub8(b_,q,(cc_&C)?1:0);break;case 4:b_&=q;cc_&=static_cast<u8>(~V);nz8(b_);break;case 5:{u8 z=b_&q;cc_&=static_cast<u8>(~V);nz8(z);break;}case 6:b_=q;cc_&=static_cast<u8>(~V);nz8(b_);break;case 8:b_^=q;cc_&=static_cast<u8>(~V);nz8(b_);break;case 9:b_=add8(b_,q,(cc_&C)?1:0);break;case 10:b_|=q;cc_&=static_cast<u8>(~V);nz8(b_);break;case 11:b_=add8(b_,q,0);break;}return cy;}
int M6801::step(){
 bool defer=irq_defer_;irq_defer_=false;
 int z=defer?0:service();if(z){cycles_+=z;return z;}if(wai_||sleep_){cycles_++;return 1;}u8 op=f8();int cy=1;
 // HD63701 trap opcodes are not inert illegal instructions.  The CPU backs
 // PC up to the faulting opcode, stacks the normal interrupt frame, masks IRQ
 // and vectors through $FFEE.  The trap entry itself costs the normal 12
 // interrupt cycles in addition to the four-cycle illegal-opcode slot.
 const bool trapOp=(op==0x00||op==0x02||op==0x03||op==0x14||op==0x15||
                    (op>=0x1c&&op<=0x1f)||op==0x41||op==0x42||op==0x45||
                    op==0x4b||op==0x4e||op==0x51||op==0x52||op==0x55||
                    op==0x5b||op==0x5e||op==0x87||op==0x8f||op==0xc7||
                    op==0xcd||op==0xcf);
 if(trapOp){pc_=static_cast<u16>(pc_-1);pushAll();cc_|=I;pc_=r16(0xffee);cy=kHd63701Cycles[op]+12;cycles_+=cy;return cy;}
 if((op&0xc0)==0x80)cy=groupA(op,(op>>4)&3);else if((op&0xc0)==0xc0)cy=groupB(op,(op>>4)&3);else if((op&0xf0)==0x40|| (op&0xf0)==0x50){bool st=false;if((op&0xf0)==0x40)a_=unary(op,a_,st);else b_=unary(op,b_,st);cy=2;}else if((op&0xf0)==0x60||(op&0xf0)==0x70){
   // HD6301 immediate-memory AIM/OIM/EIM/TIM extensions.
   u8 lo=op&15;if(lo==1||lo==2||lo==5||lo==11){u8 imm=f8();u16 ad=((op&0xf0)==0x60)?static_cast<u16>(x_+f8()):static_cast<u16>(f8());u8 v=r8(ad),r=v;if(lo==1)r=v&imm;else if(lo==2)r=v|imm;else if(lo==5)r=v^imm;else r=v&imm;cc_&=static_cast<u8>(~(N|Z|V));nz8(r);if(lo!=11)w8(ad,r);cy=6;}
   else {u16 ad=((op&0xf0)==0x60)?static_cast<u16>(x_+f8()):f16();if(lo==14){pc_=ad;cy=3;}else{u8 v=r8(ad);bool st=false;u8 r=unary(op,v,st);if(st)w8(ad,r);cy=6;}}
 }else switch(op){
  case 0x01:cy=2;break;case 0x04:{u16 d=(a_<<8)|b_;u8 c=d&1;d>>=1;a_=d>>8;b_=d;cc_&=static_cast<u8>(~(N|Z|V|C));nz16(d);if(c)cc_|=C|V;cy=3;break;}case 0x05:{u16 d=(a_<<8)|b_;u8 c=(d>>15)&1;d<<=1;a_=d>>8;b_=d;cc_&=static_cast<u8>(~(N|Z|V|C));nz16(d);if(c)cc_|=C;if((((cc_&N)!=0)?1:0)^c)cc_|=V;cy=3;break;}
  case 0x06:cc_=a_;irq_defer_=true;cy=2;break;case 0x07:a_=cc_;cy=2;break;case 0x08:x_++;cc_&=static_cast<u8>(~Z);if(!x_)cc_|=Z;cy=3;break;case 0x09:x_--;cc_&=static_cast<u8>(~Z);if(!x_)cc_|=Z;cy=3;break;case 0x0a:cc_&=static_cast<u8>(~V);cy=2;break;case 0x0b:cc_|=V;cy=2;break;case 0x0c:cc_&=static_cast<u8>(~C);cy=2;break;case 0x0d:cc_|=C;cy=2;break;case 0x0e:{const bool wasMasked=(cc_&I)!=0;cc_&=static_cast<u8>(~I);if(wasMasked)irq_defer_=true;cy=2;break;}case 0x0f:cc_|=I;cy=2;break;
  case 0x10:a_=sub8(a_,b_,0);cy=2;break;case 0x11:(void)sub8(a_,b_,0);cy=2;break;
  // HD63701 undocumented $12/$13 behavior, matching the reference core.
  case 0x12:case 0x13:x_=static_cast<u16>(x_+r8(static_cast<u16>(sp_+1)));cy=4;break;
  case 0x16:b_=a_;cc_&=static_cast<u8>(~V);nz8(b_);cy=2;break;case 0x17:a_=b_;cc_&=static_cast<u8>(~V);nz8(a_);cy=2;break;case 0x18:{u16 d=(a_<<8)|b_;a_=x_>>8;b_=x_;x_=d;cy=3;break;}case 0x19:{unsigned adj=0;bool c=cc_&C;if((a_&15)>9||(cc_&H))adj|=6;if(a_>0x99||c){adj|=0x60;c=true;}unsigned r=a_+adj;a_=r;cc_&=static_cast<u8>(~(N|Z|V|C));nz8(a_);if(c||r>255)cc_|=C;cy=2;break;}case 0x1a:sleep_=true;cy=2;break;case 0x1b:a_=add8(a_,b_,0);cy=2;break;
  case 0x20:case 0x21:case 0x22:case 0x23:case 0x24:case 0x25:case 0x26:case 0x27:case 0x28:case 0x29:case 0x2a:case 0x2b:case 0x2c:case 0x2d:case 0x2e:case 0x2f:{s8 r=static_cast<s8>(f8());if(cond(op&15))pc_=static_cast<u16>(pc_+r);cy=3;break;}
  case 0x30:x_=static_cast<u16>(sp_+1);cy=3;break;case 0x31:sp_++;cy=3;break;case 0x32:a_=q8();cy=4;break;case 0x33:b_=q8();cy=4;break;case 0x34:sp_--;cy=3;break;case 0x35:sp_=static_cast<u16>(x_-1);cy=3;break;case 0x36:p8(a_);cy=4;break;case 0x37:p8(b_);cy=4;break;case 0x38:x_=q16();cy=5;break;case 0x39:pc_=q16();cy=5;break;case 0x3a:x_=static_cast<u16>(x_+b_);cy=3;break;case 0x3b:cc_=q8();b_=q8();a_=q8();x_=q16();pc_=q16();cy=10;break;case 0x3c:p16(x_);cy=5;break;case 0x3d:{u16 r=static_cast<u16>(a_)*b_;a_=r>>8;b_=r;cc_&=static_cast<u8>(~(C|Z));if(!r)cc_|=Z;if(r&0x80)cc_|=C;cy=10;break;}case 0x3e:pushAll();wai_=true;cy=9;break;case 0x3f:pushAll();cc_|=I;pc_=r16(0xfffa);cy=12;break;default:++unsupported_opcodes_;cy=1;break;}
 // The CUS64 is an HD63701V0, whose instruction timing differs
 // substantially from the older MC6801/6803 table. Behavior above selects
 // the operation; timing comes from the HD63701 table.
 cy=kHd63701Cycles[op];
 cycles_+=cy;return cy;}
}
