// Created by Jacob Hodgkins
#pragma once
#include "../core/Types.h"
#include "M6502Bus.h"
namespace board_centipede {
struct M6502State { u16 pc; u8 a,x,y,s,p; u64 cycles; bool irq; bool jammed; };
class M6502 {
public:
    M6502();
    void attachBus(M6502Bus* b) { bus_=b; }
    void reset();
    int step();
    void setIRQ(bool level) { irq_=level; }
    bool irq() const { return irq_; }
    u16 pc() const { return pc_; }
    u64 totalCycles() const { return cycles_; }
    bool jammed() const { return jammed_; }
    M6502State state() const;
private:
    enum { C=0x01,Z=0x02,I=0x04,D=0x08,B=0x10,U=0x20,V=0x40,N=0x80 };
    M6502Bus* bus_; u16 pc_; u8 a_,x_,y_,s_,p_; u64 cycles_; bool irq_, jammed_;
    u8 rd(u16 a); void wr(u16 a,u8 v); u8 fetch(); u16 fetch16(); u16 read16(u16 a);
    void push(u8 v); u8 pop(); void setNZ(u8 v); void setFlag(u8 f,bool on);
    u16 zp(); u16 zpx(); u16 zpy(); u16 abs(); u16 abx(bool& cross); u16 aby(bool& cross); u16 izx(); u16 izy(bool& cross); u16 ind();
    void adc(u8 v); void sbc(u8 v); void cmp(u8 r,u8 v); void branch(bool cond,int& cyc);
    void serviceIRQ();
};
}
