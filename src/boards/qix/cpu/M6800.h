#pragma once
#include "../core/Types.h"
#include <functional>
#include <array>
namespace board_qix {
class M6800 {
public:
 using Read=std::function<u8(u16)>; using Write=std::function<void(u16,u8)>;
 M6800(); void connect(Read,Write); void reset(); int step(); void setIRQ(bool v){irq_=v;} void pulseNMI(){nmi_=true;}
 u16 pc()const{return pc_;} u16 x()const{return x_;} u16 sp()const{return sp_;} u8 a()const{return a_;} u8 b()const{return b_;} u8 cc()const{return cc_;} u64 totalCycles()const{return cycles_;} u64 unsupportedOpcodes()const{return unsupported_opcodes_;} u64 unsupportedOpcodeCount(u8 op)const{return unsupported_hist_[op];}
private:
 enum{C=1,V=2,Z=4,N=8,I=0x10,H=0x20}; Read rd_;Write wr_;u8 a_,b_,cc_;u16 x_,sp_,pc_;u64 cycles_,unsupported_opcodes_;std::array<u64,256> unsupported_hist_;bool irq_,nmi_,wai_;int irq_inhibit_;
 u8 r8(u16 a){return rd_?rd_(a):0xff;}void w8(u16 a,u8 v){if(wr_)wr_(a,v);}u16 r16(u16 a){return (u16(r8(a))<<8)|r8(u16(a+1));}
 u8 f8(){return r8(pc_++);}u16 f16(){u16 v=u16(f8())<<8;return v|f8();}void push(u8 v){w8(sp_--,v);}u8 pull(){return r8(++sp_);}void push16(u16 v){push(u8(v));push(u8(v>>8));}u16 pull16(){u16 v=u16(pull())<<8;return v|pull();}
 void markUnsupported(u8 op){++unsupported_opcodes_;++unsupported_hist_[op];} void nz(u8);void nz16(u16);u8 add(u8,u8,bool);u8 sub(u8,u8,bool);u16 sub16(u16,u16);void cmpx(u16);u8 unary(u8,u8,bool&);bool cond(int)const;void stackAll();void interrupt(u16);
};}
