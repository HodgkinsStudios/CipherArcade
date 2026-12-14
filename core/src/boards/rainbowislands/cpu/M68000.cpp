#include "M68000.h"
#include <cstring>
#include <limits>
namespace board_rainbowislands {
namespace {
const u16 C=1,V=2,Z=4,N=8,X=16,S=0x2000,T=0x8000;
inline bool memAlterable(int m,int r){return (m>=2&&m<=6)||(m==7&&r<=1);}
inline bool dataAlterable(int m,int r){return m==0||memAlterable(m,r);}
inline bool dataSource(int m,int r){return m==0||(m>=2&&m<=6)||(m==7&&r<=4);}
inline bool dataOrAddressSource(int m,int r,bool allowAddressRegister){return dataSource(m,r)||(m==1&&allowAddressRegister);}
}
M68000::M68000():bus_(0),pc_(0),usp_(0),ssp_(0),sr_(0x2700),irq_(0),stopped_(false),halted_(false),suppress_trace_(false),handling_group0_(false),insns_(0),cycles_(0),illegal_(0),misaligned_(0),address_errors_(0),trace_exceptions_(0),last_address_error_addr_(0),last_address_error_ssw_(0),last_illegal_pc_(0),last_illegal_op_(0),op_(0){std::memset(d_,0,sizeof d_);std::memset(a_,0,sizeof a_);}
void M68000::connectBus(M68000Bus*b){bus_=b;}
u16 M68000::fetch16(){u32 a=pc_&0xffffff;if(a&1){++misaligned_;throw AddressFault{a,false,true};}u16 v=bus_->read16(a);pc_=(pc_+2)&0xffffff;return v;} u32 M68000::fetch32(){u32 h=fetch16();return(h<<16)|fetch16();}
u32 M68000::read(u32 a,Size s){a&=0xffffff;if(s!=Byte&&(a&1)){++misaligned_;throw AddressFault{a,false,false};}if(s==Byte)return bus_->read8(a);if(s==Word)return bus_->read16(a);return((u32)bus_->read16(a)<<16)|bus_->read16((a+2)&0xffffff);}
void M68000::write(u32 a,Size s,u32 v){a&=0xffffff;if(s!=Byte&&(a&1)){++misaligned_;throw AddressFault{a,true,false};}if(s==Byte)bus_->write8(a,(u8)v);else if(s==Word)bus_->write16(a,(u16)v);else{bus_->write16(a,(u16)(v>>16));bus_->write16((a+2)&0xffffff,(u16)v);}}
u32 M68000::mask(Size s)const{return s==Byte?0xffu:s==Word?0xffffu:0xffffffffu;} u32 M68000::sign(u32 v,Size s)const{if(s==Byte)return(u32)(s32)(s8)v;if(s==Word)return(u32)(s32)(s16)v;return v;}
void M68000::push16(u16 v){a_[7]-=2;write(a_[7],Word,v);}void M68000::push32(u32 v){a_[7]-=4;write(a_[7],Long,v);}u16 M68000::pop16(){u16 v=(u16)read(a_[7],Word);a_[7]+=2;return v;}u32 M68000::pop32(){u32 v=read(a_[7],Long);a_[7]+=4;return v;}
void M68000::reset(){std::memset(d_,0,sizeof d_);std::memset(a_,0,sizeof a_);sr_=0x2700;usp_=0;stopped_=false;halted_=false;suppress_trace_=false;handling_group0_=false;irq_=0;insns_=cycles_=illegal_=misaligned_=address_errors_=trace_exceptions_=0;last_address_error_addr_=0;last_address_error_ssw_=0;last_illegal_pc_=0;last_illegal_op_=0;op_=0;a_[7]=read(0,Long);ssp_=a_[7];pc_=read(4,Long)&0xffffff;
 // Fetching the first instruction is the final phase of reset exception
 // processing. If the reset PC is odd, that address error occurs during
 // reset processing and therefore double-faults/halts the base MC68000.
 if(pc_&1){halted_=true;++address_errors_;++misaligned_;last_address_error_addr_=pc_;last_address_error_ssw_=0x0016;}
}
void M68000::setIrq(int l){irq_=l<0?0:(l>7?7:l);}
void M68000::setSR(u16 ns){
 const bool oldS=(sr_&S)!=0,newS=(ns&S)!=0;
 if(oldS&&!newS){ssp_=a_[7];a_[7]=usp_;}
 else if(!oldS&&newS){usp_=a_[7];a_[7]=ssp_;}
 sr_=ns;
}
void M68000::exception(int vec,u32 savedPc){
 const u16 oldsr=sr_;
 const u32 framePc=(savedPc==0xffffffffu)?pc_:(savedPc&0xffffff);
 if(!(oldsr&S)){usp_=a_[7];a_[7]=ssp_;}
 sr_=(u16)((oldsr|S)&~T);
 push32(framePc);push16(oldsr);
 pc_=read((u32)vec*4,Long)&0xffffff;stopped_=false;
}
u16 M68000::addressStatusWord(const AddressFault& f,u16 oldsr)const{
 // MC68000 group-0 special status word: R/W, I/N, then FC2..FC0.
 // Function codes: user data=1, user program=2, supervisor data=5, supervisor program=6.
 const bool supervisor=(oldsr&S)!=0;
 const u16 fc=(u16)(supervisor?(f.instruction?6:5):(f.instruction?2:1));
 return (u16)((f.write?0:0x10)|(f.instruction?0:0x08)|fc);
}
void M68000::addressException(const AddressFault& f){
 ++address_errors_;last_address_error_addr_=f.addr&0xffffff;
 const u16 oldsr=sr_;last_address_error_ssw_=addressStatusWord(f,oldsr);
 if(handling_group0_){halted_=true;stopped_=false;return;}
 handling_group0_=true;
 if(!(oldsr&S)){usp_=a_[7];a_[7]=ssp_;}
 sr_=(u16)((oldsr|S)&~T);
 // A second address error while constructing a group-0 frame halts the 68000.
 if(a_[7]&1){halted_=true;stopped_=false;handling_group0_=false;return;}
 // Push in reverse order so the final SP layout is:
 // SSW, fault address, instruction register, old SR, old PC.
 a_[7]-=4;bus_->write16(a_[7]&0xffffff,(u16)(pc_>>16));bus_->write16((a_[7]+2)&0xffffff,(u16)pc_);
 a_[7]-=2;bus_->write16(a_[7]&0xffffff,oldsr);
 a_[7]-=2;bus_->write16(a_[7]&0xffffff,op_);
 a_[7]-=4;bus_->write16(a_[7]&0xffffff,(u16)(f.addr>>16));bus_->write16((a_[7]+2)&0xffffff,(u16)f.addr);
 a_[7]-=2;bus_->write16(a_[7]&0xffffff,last_address_error_ssw_);
 pc_=((u32)bus_->read16(12)<<16)|bus_->read16(14);pc_&=0xffffff;
 // The first handler fetch is the final phase of group-0 exception processing.
 // An odd handler PC would immediately cause another address error, which
 // double-faults and halts the MC68000 rather than building another frame.
 if(pc_&1){halted_=true;stopped_=false;handling_group0_=false;return;}
 stopped_=false;handling_group0_=false;
}
void M68000::privilege(){suppress_trace_=true;exception(8,(pc_-2)&0xffffff);}
void M68000::illegal(u16 op,u32 p){suppress_trace_=true;illegal_++;last_illegal_pc_=p;last_illegal_op_=op;exception(4,p);}
void M68000::setNZ(u32 v,Size s){u32 m=mask(s),ms=s==Byte?0x80:s==Word?0x8000:0x80000000u;sr_&=~(N|Z|V|C);v&=m;if(v==0)sr_|=Z;if(v&ms)sr_|=N;}
void M68000::setLogic(u32 v,Size s){setNZ(v,s);}
bool M68000::cond(int c)const{bool cc=sr_&C,v=sr_&V,z=sr_&Z,n=sr_&N;switch(c&15){case 0:return true;case 1:return false;case 2:return !cc&&!z;case 3:return cc||z;case 4:return !cc;case 5:return cc;case 6:return !z;case 7:return z;case 8:return !v;case 9:return v;case 10:return !n;case 11:return n;case 12:return n==v;case 13:return n!=v;case 14:return !z&&(n==v);default:return z||(n!=v);}}
u32 M68000::aluAdd(u32 src,u32 dst,Size s,bool withX){u64 m=mask(s);const bool oldZ=(sr_&Z)!=0;u64 a=dst&m,b=src&m,xi=withX&&(sr_&X)?1:0,r=a+b+xi;u32 rr=(u32)r&(u32)m;u32 signb=s==Byte?0x80:s==Word?0x8000:0x80000000u;sr_&=~(N|Z|V|C|X);if(rr==0&&(!withX||oldZ))sr_|=Z;if(rr&signb)sr_|=N;if((~(a^b)&(a^rr)&signb)!=0)sr_|=V;if(r>m)sr_|=C|X;return rr;}
u32 M68000::aluSub(u32 src,u32 dst,Size s,bool withX){u64 m=mask(s);const bool oldZ=(sr_&Z)!=0;u64 a=dst&m,b=src&m,xi=withX&&(sr_&X)?1:0;u32 rr=(u32)(a-b-xi)&(u32)m;u32 signb=s==Byte?0x80:s==Word?0x8000:0x80000000u;sr_&=~(N|Z|V|C|X);if(rr==0&&(!withX||oldZ))sr_|=Z;if(rr&signb)sr_|=N;if(((a^b)&(a^rr)&signb)!=0)sr_|=V;if(b+xi>a)sr_|=C|X;return rr;}
u8 M68000::bcdAdd(u8 src,u8 dst){const bool oz=sr_&Z;unsigned x=(sr_&X)?1:0,lo=(dst&15)+(src&15)+x,sum=(dst&0xf0)+(src&0xf0)+lo;if(lo>9)sum+=6;bool carry=sum>0x99;if(carry)sum+=0x60;u8 r=(u8)sum;sr_&=~(X|C|Z);if(carry)sr_|=X|C;if(r==0&&oz)sr_|=Z;return r;}
u8 M68000::bcdSub(u8 src,u8 dst){const bool oz=sr_&Z;int x=(sr_&X)?1:0,d=int(dst)-int(src)-x;if(int(dst&15)-x<int(src&15))d-=6;bool borrow=d<0;if(borrow)d-=0x60;u8 r=(u8)d;sr_&=~(X|C|Z);if(borrow)sr_|=X|C;if(r==0&&oz)sr_|=Z;return r;}
M68000::EA M68000::ea(int mode,int reg,Size s,bool allowImm){EA e={mode,reg,s,0,false,false,true,false,0,false,false,false};int inc=(s==Byte?(reg==7?2:1):(int)s);switch(mode){case 0:e.isReg=true;break;case 1:e.isReg=true;e.isAReg=true;break;case 2:e.addr=a_[reg];break;case 3:e.addr=a_[reg];e.postinc=true;break;case 4:a_[reg]-=inc;e.addr=a_[reg];e.predec=true;break;case 5:e.addr=(a_[reg]+(s16)fetch16())&0xffffff;break;case 6:{u16 x=fetch16();s8 disp=(s8)x;int xr=(x>>12)&7;u32 xv=(x&0x8000)?a_[xr]:d_[xr];if(!(x&0x0800))xv=(u32)(s32)(s16)xv;e.addr=(a_[reg]+(s32)disp+xv)&0xffffff;break;}case 7:switch(reg){case 0:e.addr=(u32)(s32)(s16)fetch16()&0xffffff;break;case 1:e.addr=fetch32()&0xffffff;break;case 2:{u32 b=pc_;e.addr=(b+(s16)fetch16())&0xffffff;break;}case 3:{u32 b=pc_;u16 x=fetch16();s8 disp=(s8)x;int xr=(x>>12)&7;u32 xv=(x&0x8000)?a_[xr]:d_[xr];if(!(x&0x0800))xv=(u32)(s32)(s16)xv;e.addr=(b+(s32)disp+xv)&0xffffff;break;}case 4:if(!allowImm){e.valid=false;break;}e.immediate=true;if(s==Byte)e.imm=fetch16()&0xff;else if(s==Word)e.imm=fetch16();else e.imm=fetch32();break;default:e.valid=false;}break;default:e.valid=false;}return e;}
u32 M68000::eaRead(EA&e){if(!e.valid)return 0;u32 v;if(e.immediate)v=e.imm;else if(e.isReg){v=e.isAReg?a_[e.reg]:d_[e.reg];v&=mask(e.size);}else v=read(e.addr,e.size);if(e.postinc&&!e.postdone){int inc=e.size==Byte?(e.reg==7?2:1):(int)e.size;a_[e.reg]+=inc;e.postdone=true;}return v;}
void M68000::eaWrite(EA&e,u32 v){if(!e.valid||e.immediate)return;v&=mask(e.size);if(e.isReg){u32*m=e.isAReg?a_:d_;if(e.size==Byte)m[e.reg]=(m[e.reg]&~0xffu)|v;else if(e.size==Word)m[e.reg]=(m[e.reg]&~0xffffu)|v;else m[e.reg]=v;}else write(e.addr,e.size,v);if(e.postinc&&!e.postdone){int inc=e.size==Byte?(e.reg==7?2:1):(int)e.size;a_[e.reg]+=inc;e.postdone=true;}}
u32 M68000::eaAddress(int mode,int reg){EA e=ea(mode,reg,Long,false);return e.valid&&!e.isReg?e.addr:0;}
int M68000::eaCycles(const EA&e,bool wr)const{
 (void)wr;
 if(e.isReg)return 0;
 if(e.immediate)return e.size==Long?8:4;
 const bool l=e.size==Long;
 switch(e.mode){
  case 2:case 3:return l?8:4;
  case 4:return l?10:6;
  case 5:return l?12:8;
  case 6:return l?14:10;
  case 7:switch(e.reg){case 0:return l?12:8;case 1:return l?16:12;case 2:return l?12:8;case 3:return l?14:10;default:return 0;}
  default:return 0;
 }
}
int M68000::moveCycles(Size s,const EA&src,const EA&dst)const{
 int base=4;
 if(!dst.isReg){
  const bool l=s==Long;
  switch(dst.mode){
   case 2:case 3:case 4:base=l?12:8;break;
   case 5:base=l?16:12;break;
   case 6:base=l?18:14;break;
   case 7:base=dst.reg==0?(l?16:12):dst.reg==1?(l?20:16):4;break;
   default:base=4;break;
  }
 }
 return base+eaCycles(src,false);
}
int M68000::controlCycles(int kind,int mode,int reg)const{
 // kind: 0 JMP, 1 JSR, 2 LEA, 3 PEA. MC68000 16-bit bus table 8-10.
 int col=-1;
 if(mode==2)col=0; else if(mode==5)col=3; else if(mode==6)col=4;
 else if(mode==7){if(reg==0)col=5;else if(reg==1)col=6;else if(reg==2)col=7;else if(reg==3)col=8;}
 if(col<0)return -1;
 static const int t[4][9]={
  {8,-1,-1,10,14,10,12,10,14},
  {16,-1,-1,18,22,18,20,18,22},
  {4,-1,-1,8,12,8,12,8,12},
  {12,-1,-1,16,20,16,20,16,20}};
 return t[kind][col];
}
int M68000::movemCycles(bool memToReg,Size s,int mode,int reg,int count)const{
 const int per=s==Long?8:4;
 int base=-1;
 if(memToReg){
  if(mode==2||mode==3)base=12; else if(mode==5)base=16; else if(mode==6)base=18;
  else if(mode==7){if(reg==0)base=16;else if(reg==1)base=20;else if(reg==2)base=16;else if(reg==3)base=18;}
 }else{
  if(mode==2||mode==4)base=8; else if(mode==5)base=12; else if(mode==6)base=14;
  else if(mode==7){if(reg==0)base=12;else if(reg==1)base=16;}
 }
 return base<0?-1:base+per*count;
}
int M68000::execMove(u16 op){u32 p=(pc_-2)&0xffffff;int top=op>>12;Size s=top==1?Byte:top==3?Word:Long;int dm=(op>>6)&7,dr=(op>>9)&7,sm=(op>>3)&7,sr=op&7;EA src=ea(sm,sr,s,true);if(!src.valid||!dataOrAddressSource(sm,sr,s!=Byte)){illegal(op,p);return 34;}u32 v=eaRead(src);if(dm==1){if(s==Byte){illegal(op,p);return 34;}if(s==Word)v=sign(v,Word);a_[dr]=v;return 4+eaCycles(src,false);}EA dst=ea(dm,dr,s,false);if(!dst.valid||!dataAlterable(dm,dr)){illegal(op,p);return 34;}eaWrite(dst,v);setLogic(v,s);return moveCycles(s,src,dst);}
int M68000::exec0(u16 op){u32 p=(pc_-2)&0xffffff;
 // Exact immediate to CCR/SR forms.
 if(op==0x003c||op==0x023c||op==0x0a3c){u16 v=fetch16();u16 ccr=sr_&0x1f;if(op==0x003c)ccr|=v;else if(op==0x023c)ccr&=v;else ccr^=v;sr_=(sr_&~0x1f)|(ccr&0x1f);return 20;}
 if(op==0x007c||op==0x027c||op==0x0a7c){if(!(sr_&S)){privilege();return 34;}u16 v=fetch16(),ns=sr_;if(op==0x007c)ns|=v;else if(op==0x027c)ns&=v;else ns^=v;setSR(ns);return 20;}
 // static bit operations
 if((op&0xff00)==0x0800){int kind=(op>>6)&3;u32 bit=fetch16();int m=(op>>3)&7,r=op&7;Size s=m==0?Long:Byte;EA e=ea(m,r,s,false);if(!e.valid||(kind==0?!dataSource(m,r):!dataAlterable(m,r))){illegal(op,p);return 34;}u32 v=eaRead(e),b=1u<<(bit%(s==Long?32:8));sr_=(sr_&~Z)|((v&b)?0:Z);if(kind==1)v^=b;else if(kind==2)v&=~b;else if(kind==3)v|=b;if(kind)eaWrite(e,v);int base;if(e.isReg)base=kind==0?10:kind==2?14:12;else base=kind==0?8:12;return base+eaCycles(e,kind!=0);}
 // dynamic bit ops / MOVEP
 if((op&0xf100)==0x0100){int kind=(op>>6)&3, dn=(op>>9)&7,m=(op>>3)&7,r=op&7;if(m==1){int disp=(s16)fetch16();u32 a=a_[r]+disp;u32 v=d_[dn];if(kind==0){u16 w=(bus_->read8(a)<<8)|bus_->read8(a+2);d_[dn]=(d_[dn]&0xffff0000)|w;}else if(kind==1){u32 q=(bus_->read8(a)<<24)|(bus_->read8(a+2)<<16)|(bus_->read8(a+4)<<8)|bus_->read8(a+6);d_[dn]=q;}else if(kind==2){bus_->write8(a,(v>>8)&255);bus_->write8(a+2,v&255);}else{bus_->write8(a,(v>>24)&255);bus_->write8(a+2,(v>>16)&255);bus_->write8(a+4,(v>>8)&255);bus_->write8(a+6,v&255);}return (kind&1)?24:16;}Size s=m==0?Long:Byte;EA e=ea(m,r,s,false);if(!e.valid||(kind==0?!dataSource(m,r):!dataAlterable(m,r))){illegal(op,p);return 34;}u32 v=eaRead(e),b=1u<<(d_[dn]%(s==Long?32:8));sr_=(sr_&~Z)|((v&b)?0:Z);if(kind==1)v^=b;else if(kind==2)v&=~b;else if(kind==3)v|=b;if(kind)eaWrite(e,v);int base;if(e.isReg)base=kind==0?6:kind==2?10:8;else base=kind==0?4:8;return base+eaCycles(e,kind!=0);}
 // immediate ALU
 int family=(op>>8)&15;if(family==0||family==2||family==4||family==6||family==10||family==12){int sc=(op>>6)&3;if(sc==3){illegal(op,p);return 34;}Size s=sc==0?Byte:sc==1?Word:Long;u32 imm=s==Long?fetch32():fetch16();if(s==Byte)imm&=255;int m=(op>>3)&7,r=op&7;EA e=ea(m,r,s,false);if(!e.valid||!dataAlterable(m,r)){illegal(op,p);return 34;}u32 dst=eaRead(e),res=dst;bool cmp=family==12;switch(family){case 0:res=dst|imm;setLogic(res,s);break;case 2:res=dst&imm;setLogic(res,s);break;case 4:res=aluSub(imm,dst,s,false);break;case 6:res=aluAdd(imm,dst,s,false);break;case 10:res=dst^imm;setLogic(res,s);break;case 12:{u16 oldx=sr_&X;aluSub(imm,dst,s,false);sr_=(sr_&~X)|oldx;break;} }if(!cmp)eaWrite(e,res);int base;if(cmp)base=e.isReg?(s==Long?14:8):(s==Long?12:8);else if(family==2)base=e.isReg?(s==Long?14:8):(s==Long?20:12);else base=e.isReg?(s==Long?16:8):(s==Long?20:12);return base+(e.isReg?0:eaCycles(e,!cmp));}
 illegal(op,p);return 34;}
int M68000::exec4(u16 op){u32 p=(pc_-2)&0xffffff;
 if(op==0x4e71)return 4;
 if(op==0x4e70){if(!(sr_&S)){privilege();return 34;}return 132;}
 if(op==0x4e72){if(!(sr_&S)){privilege();return 34;}u16 ns=fetch16();setSR(ns);stopped_=true;return 4;}
 if(op==0x4e73){if(!(sr_&S)){privilege();return 34;}u16 ns=pop16();u32 np=pop32();setSR(ns);pc_=np&0xffffff;return 20;}
 if(op==0x4e75){pc_=pop32()&0xffffff;return 16;}
 if(op==0x4e76){if(sr_&V){exception(7);return 34;}return 4;}
 if(op==0x4e77){u16 ccr=pop16();pc_=pop32()&0xffffff;sr_=(sr_&~0x1f)|(ccr&0x1f);return 20;}
 if((op&0xfff0)==0x4e40){exception(32+(op&15));return 34;}
 if((op&0xfff8)==0x4e50){int r=op&7;push32(a_[r]);a_[r]=a_[7];a_[7]=(a_[7]+(s16)fetch16())&0xffffffff;return 16;}if((op&0xfff8)==0x4e58){int r=op&7;a_[7]=a_[r];a_[r]=pop32();return 12;}
 if((op&0xfff0)==0x4e60){
  int r=op&7;
  if(!(sr_&S)){privilege();return 34;}
  // 4E60+An = MOVE An,USP; 4E68+An = MOVE USP,An.
  if(op&8)a_[r]=usp_;else usp_=a_[r];
  return 4;
 }
 if((op&0xffc0)==0x4e80||(op&0xffc0)==0x4ec0){bool jsr=(op&0xffc0)==0x4e80;int m=(op>>3)&7,r=op&7;int cyc=controlCycles(jsr?1:0,m,r);if(cyc<0){illegal(op,p);return 34;}u32 a=eaAddress(m,r);if(jsr)push32(pc_);pc_=a&0xffffff;return cyc;}
 if((op&0xf1c0)==0x41c0){int an=(op>>9)&7,m=(op>>3)&7,r=op&7;int cyc=controlCycles(2,m,r);if(cyc<0){illegal(op,p);return 34;}u32 a=eaAddress(m,r);a_[an]=a;return cyc;}
 if((op&0xffc0)==0x4840){int m=(op>>3)&7,r=op&7;if(m==0){u32 v=d_[r];d_[r]=(v<<16)|(v>>16);setLogic(d_[r],Long);return 4;}int cyc=controlCycles(3,m,r);if(cyc<0){illegal(op,p);return 34;}u32 a=eaAddress(m,r);push32(a);return cyc;}
 if((op&0xfff8)==0x4880){int r=op&7;d_[r]=(d_[r]&0xffff0000)|((u16)(s16)(s8)d_[r]);setLogic(d_[r],Word);return 4;}if((op&0xfff8)==0x48c0){int r=op&7;d_[r]=(u32)(s32)(s16)d_[r];setLogic(d_[r],Long);return 4;}
 // MOVEM
 if((op&0xfb80)==0x4880){bool memToReg=op&0x0400;Size s=(op&0x40)?Long:Word;u16 list=fetch16();int m=(op>>3)&7,r=op&7;int n=0;for(int i=0;i<16;i++)if(list&(1u<<i))n++;int cyc=movemCycles(memToReg,s,m,r,n);if(cyc<0){illegal(op,p);return 34;}if(!memToReg&&m==4){u32 addr=a_[r];for(int bit=0;bit<16;bit++){if(list&(1u<<bit)){int rr=15-bit;addr-=s;u32 v=rr<8?d_[rr]:a_[rr-8];write(addr,s,v);}}a_[r]=addr;return cyc;}EA e=ea(m,r,s,false);if(!e.valid||e.isReg){illegal(op,p);return 34;}u32 addr=e.addr;for(int bit=0;bit<16;bit++)if(list&(1u<<bit)){if(memToReg){u32 v=read(addr,s);if(s==Word)v=sign(v,Word);if(bit<8)d_[bit]=v;else a_[bit-8]=v;}else{u32 v=bit<8?d_[bit]:a_[bit-8];write(addr,s,v);}addr+=s;}if(memToReg&&m==3)a_[r]=addr;return cyc;}
 if((op&0xffc0)==0x40c0){int m=(op>>3)&7,r=op&7;EA e=ea(m,r,Word,false);if(!e.valid||!dataAlterable(m,r)){illegal(op,p);return 34;}eaWrite(e,sr_);return e.isReg?6:8+eaCycles(e,true);}
 if((op&0xffc0)==0x44c0){int m=(op>>3)&7,r=op&7;EA e=ea(m,r,Word,true);if(!e.valid||!dataSource(m,r)){illegal(op,p);return 34;}u32 v=eaRead(e);sr_=(sr_&~0x1f)|(v&0x1f);return 12+(e.isReg?0:eaCycles(e,false));}
 if((op&0xffc0)==0x46c0){if(!(sr_&S)){privilege();return 34;}int m=(op>>3)&7,r=op&7;EA e=ea(m,r,Word,true);if(!e.valid||!dataSource(m,r)){illegal(op,p);return 34;}u32 v=eaRead(e);setSR((u16)v);return 12+(e.isReg?0:eaCycles(e,false));}
 // CHK
 if((op&0xf1c0)==0x4180){int dn=(op>>9)&7,m=(op>>3)&7,r=op&7;EA e=ea(m,r,Word,true);if(!e.valid||!dataSource(m,r)){illegal(op,p);return 34;}s16 b=(s16)eaRead(e),v=(s16)d_[dn];const int ect=eaCycles(e,false);if(v<0){sr_|=N;exception(6);return 40+ect;}if(v>b){sr_&=~N;exception(6);return 40+ect;}return 10+ect;}
 // NBCD
 if((op&0xffc0)==0x4800){int m=(op>>3)&7,r=op&7;EA e=ea(m,r,Byte,false);if(!e.valid||!dataAlterable(m,r)){illegal(op,p);return 34;}u8 v=(u8)eaRead(e);eaWrite(e,bcdSub(v,0));return e.isReg?6:8+eaCycles(e,true);}
 // CLR/NEG/NOT/TST/NEGX
 int hi=op&0xff00;if((hi==0x4200||hi==0x4400||hi==0x4600||hi==0x4a00||hi==0x4000) && !(hi==0x4a00&&((op>>6)&3)==3)){int sc=(op>>6)&3;if(sc==3){illegal(op,p);return 34;}Size s=sc==0?Byte:sc==1?Word:Long;int m=(op>>3)&7,r=op&7;EA e=ea(m,r,s,false);if(!e.valid||!dataAlterable(m,r)){illegal(op,p);return 34;}u32 v=eaRead(e),res=v;if(hi==0x4200){res=0;sr_&=~(N|V|C);sr_|=Z;}else if(hi==0x4400){res=aluSub(v,0,s,false);}else if(hi==0x4000){res=aluSub(v,0,s,true);}else if(hi==0x4600){res=(~v)&mask(s);setLogic(res,s);}else{setLogic(v,s);return 4+(e.isReg?0:eaCycles(e,false));}eaWrite(e,res);int base=e.isReg?(s==Long?6:4):(s==Long?12:8);return base+(e.isReg?0:eaCycles(e,true));}
 if((op&0xffc0)==0x4ac0){int m=(op>>3)&7,r=op&7;EA e=ea(m,r,Byte,false);if(!e.valid||!dataAlterable(m,r)){illegal(op,p);return 34;}u32 v=eaRead(e);setLogic(v,Byte);v|=0x80;eaWrite(e,v);return (e.isReg?4:14+eaCycles(e,true));}
 illegal(op,p);return 34;}
int M68000::exec5(u16 op){u32 p=(pc_-2)&0xffffff;int cc=(op>>8)&15;if((op&0xf0f8)==0x50c8){u32 base=pc_;s16 disp=(s16)fetch16();int r=op&7;if(cond(cc))return 12;u16 w=(u16)d_[r];w--;d_[r]=(d_[r]&0xffff0000)|w;if(w!=0xffff){pc_=(base+disp)&0xffffff;return 10;}return 14;}
 if((op&0xf0c0)==0x50c0){int m=(op>>3)&7,r=op&7;EA e=ea(m,r,Byte,false);if(!e.valid||!dataAlterable(m,r)){illegal(op,p);return 34;}bool yes=cond(cc);eaWrite(e,yes?0xff:0);return e.isReg?(yes?6:4):8+eaCycles(e,true);}
 int sc=(op>>6)&3;if(sc==3){illegal(op,p);return 34;}Size s=sc==0?Byte:sc==1?Word:Long;int q=(op>>9)&7;if(!q)q=8;int m=(op>>3)&7,r=op&7;if(m==1){if(s==Byte){illegal(op,p);return 34;}if(op&0x0100)a_[r]-=q;else a_[r]+=q;return 8;}EA e=ea(m,r,s,false);if(!e.valid||!dataAlterable(m,r)){illegal(op,p);return 34;}u32 v=eaRead(e),res=(op&0x0100)?aluSub(q,v,s,false):aluAdd(q,v,s,false);eaWrite(e,res);if(e.isReg)return s==Long?8:4;return (s==Long?12:8)+eaCycles(e,true);}
int M68000::exec6(u16 op){int c=(op>>8)&15;s32 disp=(s8)(op&0xff);bool word=(op&0xff)==0;u32 base=pc_;if(word)disp=(s16)fetch16();if(c==0){pc_=(base+disp)&0xffffff;return 10;}if(c==1){push32(pc_);pc_=(base+disp)&0xffffff;return 18;}if(cond(c)){pc_=(base+disp)&0xffffff;return 10;}return word?12:8;}
int M68000::exec7(u16 op){u32 p=(pc_-2)&0xffffff;if(op&0x0100){illegal(op,p);return 34;}int r=(op>>9)&7;d_[r]=(u32)(s32)(s8)op;sr_&=~(N|Z|V|C);if((s32)d_[r]<0)sr_|=N;if(d_[r]==0)sr_|=Z;return 4;}
int M68000::exec8(u16 op){u32 p=(pc_-2)&0xffffff;int dn=(op>>9)&7;int od=(op>>6)&7;Size s=(od&3)==0?Byte:(od&3)==1?Word:Long;if((op&0xf1f0)==0x8100){int rx=op&7,ry=(op>>9)&7;if(op&8){a_[rx]-=(rx==7?2:1);a_[ry]-=(ry==7?2:1);u8 src=(u8)read(a_[rx],Byte),dst=(u8)read(a_[ry],Byte);write(a_[ry],Byte,bcdSub(src,dst));return 18;}u8 res=bcdSub((u8)d_[rx],(u8)d_[ry]);d_[ry]=(d_[ry]&~0xffu)|res;return 6;}if((op&0xf1c0)==0x80c0||(op&0xf1c0)==0x81c0){bool signDiv=op&0x0100;int sm=(op>>3)&7,sr=op&7;EA e=ea(sm,sr,Word,true);if(!e.valid||!dataSource(sm,sr)){illegal(op,p);return 34;}u32 q=eaRead(e);if(!q){exception(5);return 38+eaCycles(e,false);}if(signDiv){s32 num=(s32)d_[dn];s16 den=(s16)q;if(num==std::numeric_limits<s32>::min()&&den==-1){sr_=(u16)((sr_&~C)|V);return 140;}s32 quot=num/den,rem=num%den;if(quot<-32768||quot>32767){sr_=(u16)((sr_&~C)|V);return 140;}d_[dn]=((u32)(u16)rem<<16)|(u16)quot;setLogic((u16)quot,Word);}else{u32 num=d_[dn],den=(u16)q,quot=num/den,rem=num%den;if(quot>0xffff){sr_=(u16)((sr_&~C)|V);return 140;}d_[dn]=(rem<<16)|(quot&0xffff);setLogic(quot,Word);}return (signDiv?158:140)+eaCycles(e,false);}
 int m=(op>>3)&7,r=op&7;EA e=ea(m,r,s,true);if(!e.valid||((od&4)==0?!dataSource(m,r):!memAlterable(m,r))){illegal(op,p);return 34;}if((od&4)==0){u32 src=eaRead(e);u32 dst=d_[dn]&mask(s);u32 res=dst|src;setLogic(res,s);if(s==Byte)d_[dn]=(d_[dn]&~255u)|res;else if(s==Word)d_[dn]=(d_[dn]&~65535u)|res;else d_[dn]=res;}else{u32 src=d_[dn]&mask(s),dst=eaRead(e),res=dst|src;setLogic(res,s);eaWrite(e,res);}{bool toMem=(od&4)!=0;int base=toMem?(s==Long?12:8):(s==Long?((e.isReg||e.immediate)?8:6):4);return base+eaCycles(e,toMem);}}
int M68000::exec9(u16 op){u32 p=(pc_-2)&0xffffff;int dn=(op>>9)&7,od=(op>>6)&7;if((od&3)==3){Size s=(od&4)?Long:Word;EA e=ea((op>>3)&7,op&7,s,true);if(!e.valid){illegal(op,p);return 34;}u32 src=eaRead(e);if(s==Word)src=sign(src,Word);a_[dn]-=src;int base=s==Long?((e.isReg||e.immediate)?8:6):8;return base+eaCycles(e,false);}Size s=(od&3)==0?Byte:(od&3)==1?Word:Long;if((op&0xf130)==0x9100){int rx=op&7,ry=(op>>9)&7;u32 src,dst;if(op&8){int inc=s==Byte?(rx==7?2:1):(int)s;a_[rx]-=inc;inc=s==Byte?(ry==7?2:1):(int)s;a_[ry]-=inc;src=read(a_[rx],s);dst=read(a_[ry],s);u32 res=aluSub(src,dst,s,true);write(a_[ry],s,res);}else{src=d_[rx];dst=d_[ry];u32 res=aluSub(src,dst,s,true);if(s==Byte)d_[ry]=(d_[ry]&~255u)|res;else if(s==Word)d_[ry]=(d_[ry]&~65535u)|res;else d_[ry]=res;}return (op&8)?(s==Long?30:18):(s==Long?8:4);}
 int m=(op>>3)&7,r=op&7;EA e=ea(m,r,s,true);if(!e.valid||((od&4)==0?!dataOrAddressSource(m,r,s!=Byte):!memAlterable(m,r))){illegal(op,p);return 34;}if((od&4)==0){u32 src=eaRead(e),dst=d_[dn]&mask(s),res=aluSub(src,dst,s,false);if(s==Byte)d_[dn]=(d_[dn]&~255u)|res;else if(s==Word)d_[dn]=(d_[dn]&~65535u)|res;else d_[dn]=res;}else{u32 src=d_[dn]&mask(s),dst=eaRead(e),res=aluSub(src,dst,s,false);eaWrite(e,res);}{bool toMem=(od&4)!=0;int base=toMem?(s==Long?12:8):(s==Long?((e.isReg||e.immediate)?8:6):4);return base+eaCycles(e,toMem);}}
int M68000::execB(u16 op){u32 p=(pc_-2)&0xffffff;int dn=(op>>9)&7,od=(op>>6)&7;if((od&3)==3){Size s=(od&4)?Long:Word;EA e=ea((op>>3)&7,op&7,s,true);if(!e.valid){illegal(op,p);return 34;}u32 src=eaRead(e);if(s==Word)src=sign(src,Word);u16 ox=sr_&X;aluSub(src,a_[dn],Long,false);sr_=(sr_&~X)|ox;int base=s==Long?((e.isReg||e.immediate)?8:6):6;return base+eaCycles(e,false);}Size s=(od&3)==0?Byte:(od&3)==1?Word:Long;if((op&0xf138)==0xb108){int ax=op&7,ay=dn;u32 src=read(a_[ax],s),dst=read(a_[ay],s);int inc=s==Byte?(ax==7?2:1):(int)s;a_[ax]+=inc;inc=s==Byte?(ay==7?2:1):(int)s;a_[ay]+=inc;u16 ox=sr_&X;aluSub(src,dst,s,false);sr_=(sr_&~X)|ox;return s==Long?20:12;}
 int m=(op>>3)&7,r=op&7;EA e=ea(m,r,s,true);if(!e.valid||((od&4)?!dataAlterable(m,r):!dataOrAddressSource(m,r,s!=Byte))){illegal(op,p);return 34;}u32 src=eaRead(e);if(od&4){u32 dst=src,res=dst^(d_[dn]&mask(s));setLogic(res,s);eaWrite(e,res);}else{u32 dst=d_[dn]&mask(s);u16 ox=sr_&X;aluSub(src,dst,s,false);sr_=(sr_&~X)|ox;}if(od&4)return e.isReg?(s==Long?8:4):(s==Long?12:8)+eaCycles(e,true);int base=s==Long?((e.isReg||e.immediate)?8:6):4;return base+eaCycles(e,false);}
int M68000::execC(u16 op){u32 p=(pc_-2)&0xffffff;int dn=(op>>9)&7;if((op&0xf1f0)==0xc100){int rx=op&7,ry=(op>>9)&7;if(op&8){a_[rx]-=(rx==7?2:1);a_[ry]-=(ry==7?2:1);u8 src=(u8)read(a_[rx],Byte),dst=(u8)read(a_[ry],Byte);write(a_[ry],Byte,bcdAdd(src,dst));return 18;}u8 res=bcdAdd((u8)d_[rx],(u8)d_[ry]);d_[ry]=(d_[ry]&~0xffu)|res;return 6;}if((op&0xf1f8)==0xc140||(op&0xf1f8)==0xc148||(op&0xf1f8)==0xc188){int r=op&7;if((op&0xf1f8)==0xc140){u32 t=d_[dn];d_[dn]=d_[r];d_[r]=t;}else if((op&0xf1f8)==0xc148){u32 t=a_[dn];a_[dn]=a_[r];a_[r]=t;}else{u32 t=d_[dn];d_[dn]=a_[r];a_[r]=t;}return 6;}
 if((op&0xf1c0)==0xc0c0||(op&0xf1c0)==0xc1c0){bool sg=op&0x0100;int sm=(op>>3)&7,sr=op&7;EA e=ea(sm,sr,Word,true);if(!e.valid||!dataSource(sm,sr)){illegal(op,p);return 34;}u32 v=eaRead(e);const u16 sv=(u16)v;d_[dn]=sg?(u32)((s32)(s16)sv*(s32)(s16)d_[dn]):(u32)((u32)sv*(u16)d_[dn]);setLogic(d_[dn],Long);int n=0;if(sg){u32 x=(u32)sv<<1;u32 t=(x^(x>>1))&0xffffu;while(t){n+=t&1u;t>>=1;}}else{u32 t=sv;while(t){n+=t&1u;t>>=1;}}return 38+2*n+eaCycles(e,false);}
 int od=(op>>6)&7;Size s=(od&3)==0?Byte:(od&3)==1?Word:Long;int m=(op>>3)&7,r=op&7;EA e=ea(m,r,s,true);if(!e.valid||((od&4)==0?!dataSource(m,r):!memAlterable(m,r))){illegal(op,p);return 34;}if((od&4)==0){u32 src=eaRead(e),dst=d_[dn]&mask(s),res=dst&src;setLogic(res,s);if(s==Byte)d_[dn]=(d_[dn]&~255u)|res;else if(s==Word)d_[dn]=(d_[dn]&~65535u)|res;else d_[dn]=res;}else{u32 src=d_[dn]&mask(s),dst=eaRead(e),res=dst&src;setLogic(res,s);eaWrite(e,res);}{bool toMem=(od&4)!=0;int base=toMem?(s==Long?12:8):(s==Long?((e.isReg||e.immediate)?8:6):4);return base+eaCycles(e,toMem);}}
int M68000::execD(u16 op){u32 p=(pc_-2)&0xffffff;int dn=(op>>9)&7,od=(op>>6)&7;if((od&3)==3){Size s=(od&4)?Long:Word;EA e=ea((op>>3)&7,op&7,s,true);if(!e.valid){illegal(op,p);return 34;}u32 src=eaRead(e);if(s==Word)src=sign(src,Word);a_[dn]+=src;int base=s==Long?((e.isReg||e.immediate)?8:6):8;return base+eaCycles(e,false);}Size s=(od&3)==0?Byte:(od&3)==1?Word:Long;if((op&0xf130)==0xd100){int rx=op&7,ry=dn;u32 src,dst;if(op&8){int inc=s==Byte?(rx==7?2:1):(int)s;a_[rx]-=inc;inc=s==Byte?(ry==7?2:1):(int)s;a_[ry]-=inc;src=read(a_[rx],s);dst=read(a_[ry],s);u32 res=aluAdd(src,dst,s,true);write(a_[ry],s,res);}else{src=d_[rx];dst=d_[ry];u32 res=aluAdd(src,dst,s,true);if(s==Byte)d_[ry]=(d_[ry]&~255u)|res;else if(s==Word)d_[ry]=(d_[ry]&~65535u)|res;else d_[ry]=res;}return (op&8)?(s==Long?30:18):(s==Long?8:4);}
 int m=(op>>3)&7,r=op&7;EA e=ea(m,r,s,true);if(!e.valid||((od&4)==0?!dataOrAddressSource(m,r,s!=Byte):!memAlterable(m,r))){illegal(op,p);return 34;}if((od&4)==0){u32 src=eaRead(e),dst=d_[dn]&mask(s),res=aluAdd(src,dst,s,false);if(s==Byte)d_[dn]=(d_[dn]&~255u)|res;else if(s==Word)d_[dn]=(d_[dn]&~65535u)|res;else d_[dn]=res;}else{u32 src=d_[dn]&mask(s),dst=eaRead(e),res=aluAdd(src,dst,s,false);eaWrite(e,res);}{bool toMem=(od&4)!=0;int base=toMem?(s==Long?12:8):(s==Long?((e.isReg||e.immediate)?8:6):4);return base+eaCycles(e,toMem);}}
int M68000::execE(u16 op){
 u32 p=(pc_-2)&0xffffff;
 // Memory shifts/rotates: one-bit operation on a word EA.
 if((op&0x00c0)==0x00c0){
  int type=(op>>9)&3; // 0 AS, 1 LS, 2 ROX, 3 RO
  bool left=(op&0x0100)!=0;
  int m=(op>>3)&7,r=op&7;EA e=ea(m,r,Word,false);
  if(!e.valid||!memAlterable(m,r)){illegal(op,p);return 34;}
  u32 v=eaRead(e)&0xffffu,out=v;
  bool oldX=(sr_&X)!=0,last=false,overflow=false;
  if(left){
   last=(v&0x8000)!=0;
   if(type==2) out=((v<<1)|(oldX?1:0))&0xffffu;
   else if(type==3) out=((v<<1)|(last?1:0))&0xffffu;
   else out=(v<<1)&0xffffu;
   if(type==0) overflow=((v^out)&0x8000)!=0;
  }else{
   last=(v&1)!=0;
   if(type==0) out=(v>>1)|(v&0x8000);
   else if(type==2) out=(v>>1)|(oldX?0x8000:0);
   else if(type==3) out=(v>>1)|(last?0x8000:0);
   else out=v>>1;
  }
  sr_&=~(N|Z|V|C);
  if(out==0)sr_|=Z;
  if(out&0x8000)sr_|=N;
  if(last)sr_|=C;
  if(overflow)sr_|=V;
  if(type!=3){sr_&=~X;if(last)sr_|=X;} // AS/LS/ROX update X; RO leaves it alone.
  else sr_=(sr_&~X)|(oldX?X:0);
  eaWrite(e,out);
  return 8+eaCycles(e,true);
 }
 // Register shifts/rotates.
 int cnt=(op&0x20)?(int)(d_[(op>>9)&7]&63):(int)((op>>9)&7);
 if(!(op&0x20)&&cnt==0)cnt=8;
 int type=(op>>3)&3; // 0 AS, 1 LS, 2 ROX, 3 RO
 bool left=(op&0x0100)!=0;
 Size s=((op>>6)&3)==0?Byte:((op>>6)&3)==1?Word:Long;
 int r=op&7;u32 m=mask(s),v=d_[r]&m,ms=s==Byte?0x80u:s==Word?0x8000u:0x80000000u;
 bool oldX=(sr_&X)!=0,x=oldX,last=false,overflow=false;
 if(cnt==0){
  sr_&=~(N|Z|V|C);if(v==0)sr_|=Z;if(v&ms)sr_|=N;
  if(type==2&&x)sr_|=C; // ROX copies X to C for a zero register count.
 }else{
  for(int i=0;i<cnt;i++){
   u32 before=v;
   if(left){
    last=(v&ms)!=0;
    if(type==2)v=((v<<1)|(x?1u:0u))&m;
    else if(type==3)v=((v<<1)|(last?1u:0u))&m;
    else v=(v<<1)&m;
   }else{
    last=(v&1u)!=0;
    if(type==0)v=(v>>1)|(v&ms); // arithmetic right
    else if(type==2)v=(v>>1)|(x?ms:0u);
    else if(type==3)v=(v>>1)|(last?ms:0u);
    else v>>=1;
   }
   if(type==0&&left&&((before^v)&ms))overflow=true;
   if(type!=3)x=last;
  }
  sr_&=~(N|Z|V|C);if(v==0)sr_|=Z;if(v&ms)sr_|=N;if(last)sr_|=C;if(overflow)sr_|=V;
  if(type!=3){sr_&=~X;if(x)sr_|=X;}else sr_=(sr_&~X)|(oldX?X:0);
 }
 if(s==Byte)d_[r]=(d_[r]&~255u)|v;else if(s==Word)d_[r]=(d_[r]&~65535u)|v;else d_[r]=v;
 return (s==Long?8:6)+2*cnt;
}
int M68000::step(){
 if(!bus_)return 0;
 if(halted_){cycles_+=4;return 4;}
 try{
  int masklvl=(sr_>>8)&7;
  // IPL7 is nonmaskable on the MC68000. setIrq() is a one-shot/HOLD-style
  // request in this dedicated board, so a queued level 7 represents the edge.
  if(irq_==7||irq_>masklvl){
   int l=irq_;u16 oldsr=sr_;
   if(!(oldsr&S)){usp_=a_[7];a_[7]=ssp_;}
   sr_=(u16)(((oldsr|S)&~0x8700u)|(l<<8));
   push32(pc_);push16(oldsr);pc_=read((24+l)*4,Long)&0xffffff;
   stopped_=false;irq_=0;cycles_+=44;return 44;
  }
  if(stopped_){cycles_+=4;return 4;}
  const bool trace_on_entry=(sr_&T)!=0;
  suppress_trace_=false;
  u32 p=pc_;op_=0;op_=fetch16();u16 op=op_;int c=0;int top=op>>12;
  if(top>=1&&top<=3)c=execMove(op);else switch(top){
   case 0:c=exec0(op);break;case 4:c=exec4(op);break;case 5:c=exec5(op);break;
   case 6:c=exec6(op);break;case 7:c=exec7(op);break;case 8:c=exec8(op);break;
   case 9:c=exec9(op);break;
   case 0xa:suppress_trace_=true;exception(10,p);c=34;break;
   case 0xb:c=execB(op);break;case 0xc:c=execC(op);break;case 0xd:c=execD(op);break;
   case 0xe:c=execE(op);break;
   case 0xf:suppress_trace_=true;exception(11,p);c=34;break;
   default:illegal(op,p);c=34;
  }
  ++insns_;
  // The trace decision is sampled at the beginning of the instruction. A
  // normal instruction-generated exception (TRAP/TRAPV/CHK/divide-by-zero)
  // is processed first, then trace. Illegal/unimplemented/privilege/address
  // errors suppress trace for the aborted instruction.
  if(trace_on_entry&&!suppress_trace_){exception(9);++trace_exceptions_;c+=34;}
  cycles_+=c;return c;
 }catch(const AddressFault& f){
  addressException(f);
  cycles_+=50;
  return 50;
 }
}
}
