#pragma once

// Created by Jacob Hodgkins

#include "../core/Types.h"

namespace board_qbert {
class M6502Bus { public: virtual ~M6502Bus(){} virtual u8 m6502Read(u16 a)=0; virtual void m6502Write(u16 a,u8 v)=0; };
class M6502 {
public:
    M6502();
    void connectBus(M6502Bus* b){bus_=b;}
    void reset();
    int step();
    void setIRQ(bool v){irq_=v;}
    void pulseNMI(){nmi_=true;}
    u16 pc()const{return pc_;} u8 a()const{return a_;} u8 x()const{return x_;} u8 y()const{return y_;} u8 s()const{return s_;} u8 p()const{return p_;}
    u64 unsupportedOpcodeCount()const{return unsupported_;}
private:
    enum {C=1,Z=2,I=4,D=8,B=16,U=32,V=64,N=128};
    u8 rd(u16 a); void wr(u16 a,u8 v); u8 f8(); u16 f16();
    void push(u8 v); u8 pull(); void setZN(u8 v); void interrupt(u16 vec,bool brk);
    u16 zp();u16 zpx();u16 zpy();u16 abs();u16 absx(bool*cross=0);u16 absy(bool*cross=0);u16 indx();u16 indy(bool*cross=0);
    void adc(u8 v);void sbc(u8 v);void cmp(u8 r,u8 v);u8 asl(u8 v);u8 lsr(u8 v);u8 rol(u8 v);u8 ror(u8 v);
    int branch(bool take);
    M6502Bus* bus_;u16 pc_;u8 a_,x_,y_,s_,p_;bool irq_,nmi_;u64 unsupported_;
};
}
