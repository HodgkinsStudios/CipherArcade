#pragma once
// Created by Jacob Hodgkins
#include "../core/Types.h"
#include <array>
namespace board_donkeykong3 {
class M6502Bus { public: virtual ~M6502Bus(){}; virtual u8 cpuRead(u16)=0; virtual void cpuWrite(u16,u8)=0; };
class M6502 {
public:
 M6502(); void connect(M6502Bus*b){bus_=b;} void powerOn(); void reset(); int step(); void requestNmi(){nmi_=true;}
 u16 pc()const{return pc_;} u64 totalCycles()const{return cycles_;} const std::array<u64,256>& opcodeCounts()const{return counts_;} u64 unsupportedOpcodes()const{return unsupported_;}
private:
 enum {C=1,Z=2,I=4,D=8,B=16,U=32,V=64,N=128};
 u8 r(u16 a){return bus_?bus_->cpuRead(a):0xff;} void w(u16 a,u8 v){if(bus_)bus_->cpuWrite(a,v);} u8 f8(){return r(pc_++);} u16 f16(){u8 l=f8(),h=f8();return u16(l)|(u16(h)<<8);} u16 rw(u16 a){u8 l=r(a),h=r(u16(a+1));return u16(l)|(u16(h)<<8);} 
 void push(u8 v){w(u16(0x100|sp_),v);sp_--;} u8 pull(){sp_++;return r(u16(0x100|sp_));} void nz(u8 v){p_=(p_&~(N|Z))|(v?0:Z)|(v&N);} 
 u16 zp(){return f8();} u16 zpx(){return u8(f8()+x_);} u16 zpy(){return u8(f8()+y_);} u16 abs(){return f16();} u16 abx(bool*cross=0){u16 b=f16(),a=u16(b+x_);if(cross)*cross=(b&0xff00)!=(a&0xff00);return a;} u16 aby(bool*cross=0){u16 b=f16(),a=u16(b+y_);if(cross)*cross=(b&0xff00)!=(a&0xff00);return a;} u16 izx(){u8 z=u8(f8()+x_);return u16(r(z))|(u16(r(u8(z+1)))<<8);} u16 izy(bool*cross=0){u8 z=f8();u16 b=u16(r(z))|(u16(r(u8(z+1)))<<8),a=u16(b+y_);if(cross)*cross=(b&0xff00)!=(a&0xff00);return a;} u16 ind(){u16 q=f16();return u16(r(q))|(u16(r(u16((q&0xff00)|u8(q+1))))<<8);} 
 void adc(u8 v); void sbc(u8 v){adc(u8(~v));} void cmp(u8 a,u8 v); u8 asl(u8 v);u8 lsr(u8 v);u8 rol(u8 v);u8 ror(u8 v); int branch(bool cond); void interrupt(u16 vec,bool brk);
 M6502Bus*bus_;u8 a_,x_,y_,sp_,p_;u16 pc_;bool nmi_;u64 cycles_,unsupported_;std::array<u64,256> counts_;
};}
