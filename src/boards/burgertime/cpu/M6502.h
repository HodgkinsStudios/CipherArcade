#pragma once
// Created by Jacob Hodgkins
#include "../core/Types.h"
namespace board_burgertime {
class M6502Bus {
public:
    virtual ~M6502Bus() {}
    virtual u8 read(u16 address)=0;
    virtual u8 readOpcode(u16 address) { return read(address); }
    virtual void write(u16 address,u8 value)=0;
};
class M6502 {
public:
    explicit M6502(M6502Bus& bus);
    void reset();
    int step();
    void setIRQ(bool level) { irqLine_=level; }
    void pulseIRQ() { irqPulse_=true; }
    void pulseNMI() { nmiPending_=true; }
    u16 pc() const { return pc_; }
    u8 a() const{return a_;} u8 x()const{return x_;} u8 y()const{return y_;} u8 s()const{return s_;} u8 p()const{return p_;}
    u64 cycles() const{return cycles_;}
    u64 unknownOpcodes() const{return unknown_opcodes_;}
private:
    enum Flag { C=1,Z=2,I=4,D=8,B=16,U=32,V=64,N=128 };
    M6502Bus& bus_;
    u8 a_,x_,y_,s_,p_; u16 pc_; u64 cycles_,unknown_opcodes_; bool irqLine_,irqPulse_,nmiPending_;
    u8 rd(u16 a){return bus_.read(a);} void wr(u16 a,u8 v){bus_.write(a,v);} u8 op(){return bus_.readOpcode(pc_++);} u8 fetch(){return rd(pc_++);} 
    u16 fetch16(); u16 zp(); u16 zpx(); u16 zpy(); u16 abs(); u16 absx(bool& cross); u16 absy(bool& cross); u16 indx(); u16 indy(bool& cross); u16 indirectBug(u16 a);
    void push(u8 v); u8 pull(); void setNZ(u8 v); bool flag(Flag f)const{return (p_&f)!=0;} void setFlag(Flag f,bool v){if(v)p_|=f;else p_&=~f;}
    void adc(u8 v); void sbc(u8 v); void cmp(u8 r,u8 v); u8 asl(u8 v); u8 lsr(u8 v); u8 rol(u8 v); u8 ror(u8 v);
    int branch(bool condition); int interrupt(u16 vector,bool brk);
};
}
