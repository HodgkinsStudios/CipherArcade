#pragma once
#include "../core/Types.h"
namespace board_rainbowislands {
class M68000Bus { public: virtual ~M68000Bus(){}; virtual u8 read8(u32)=0; virtual u16 read16(u32)=0; virtual void write8(u32,u8)=0; virtual void write16(u32,u16)=0; };
class M68000 {
public:
 M68000(); void connectBus(M68000Bus*); void reset(); int step(); void setIrq(int level);
 u32 pc() const{return pc_;} u16 sr() const{return sr_;} u32 d(int i)const{return d_[i&7];} u32 a(int i)const{return a_[i&7];}
 u64 instructions()const{return insns_;} u64 cycles()const{return cycles_;} u64 illegalCount()const{return illegal_;} u64 misalignedAccessCount()const{return misaligned_;}
 u64 addressErrorCount()const{return address_errors_;} u64 traceExceptionCount()const{return trace_exceptions_;} bool halted()const{return halted_;}
 u32 lastAddressErrorAddress()const{return last_address_error_addr_;} u16 lastAddressErrorSSW()const{return last_address_error_ssw_;}
 u32 lastIllegalPC()const{return last_illegal_pc_;} u16 lastIllegalOpcode()const{return last_illegal_op_;}
private:
 enum Size{Byte=1,Word=2,Long=4};
 struct EA{int mode,reg; Size size; u32 addr; bool isReg,isAReg,valid,immediate; u32 imm; bool postinc,predec,postdone;};
 struct AddressFault{u32 addr;bool write;bool instruction;};
 M68000Bus* bus_; u32 d_[8],a_[8],pc_,usp_,ssp_; u16 sr_; int irq_; bool stopped_,halted_,suppress_trace_,handling_group0_;
 u64 insns_,cycles_,illegal_,misaligned_,address_errors_,trace_exceptions_; u32 last_address_error_addr_;u16 last_address_error_ssw_;u32 last_illegal_pc_;u16 last_illegal_op_;u16 op_;
 u16 fetch16();u32 fetch32();u32 read(u32,Size);void write(u32,Size,u32);u32 mask(Size)const;u32 sign(u32,Size)const;
 EA ea(int mode,int reg,Size s,bool allowImm=true);u32 eaRead(EA&);void eaWrite(EA&,u32);u32 eaAddress(int mode,int reg);
 void setNZ(u32,Size);bool cond(int)const;void setSR(u16);void exception(int,u32 savedPc=0xffffffffu);void addressException(const AddressFault&);void privilege();void illegal(u16,u32);
 void push16(u16);void push32(u32);u16 pop16();u32 pop32(); u16 addressStatusWord(const AddressFault&,u16)const;
 int execMove(u16);int exec0(u16);int exec4(u16);int exec5(u16);int exec6(u16);int exec7(u16);int exec8(u16);int exec9(u16);int execB(u16);int execC(u16);int execD(u16);int execE(u16);
 u32 aluAdd(u32,u32,Size,bool);u32 aluSub(u32,u32,Size,bool);u8 bcdAdd(u8,u8);u8 bcdSub(u8,u8);void setLogic(u32,Size);
 int eaCycles(const EA&,bool)const; int moveCycles(Size,const EA&,const EA&)const;
 int controlCycles(int kind,int mode,int reg)const; int movemCycles(bool memToReg,Size,int mode,int reg,int count)const;
};
}
