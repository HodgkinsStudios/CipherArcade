#pragma once
#include "../core/Types.h"

namespace board_pacmania {
class M6801 {
public:
    typedef u8 (*ReadCallback)(void*,u16);
    typedef void (*WriteCallback)(void*,u16,u8);
    M6801();
    void setBus(void* context,ReadCallback r,WriteCallback w){bus_context_=context;read_cb_=r;write_cb_=w;}
    void reset();
    int step();
    void setIRQ(bool v){irq_=v;}
    void setInternalIRQ(bool v,u16 vector){internal_irq_=v;internal_irq_vector_=vector;}
    void pulseNMI(){nmi_=true;}
    u16 pc()const{return pc_;}
    u64 totalCycles()const{return cycles_;}
    u64 unsupportedOpcodes()const{return unsupported_opcodes_;}
private:
    enum:u8{C=1,V=2,Z=4,N=8,I=0x10,H=0x20};
    u8 r8(u16 a)const{return read_cb_?read_cb_(bus_context_,a):0xff;} void w8(u16 a,u8 v){if(write_cb_)write_cb_(bus_context_,a,v);} u16 r16(u16 a)const{return static_cast<u16>((r8(a)<<8)|r8(static_cast<u16>(a+1)));}
    u8 f8(){u8 v=r8(pc_);pc_++;return v;}u16 f16(){u16 v=r16(pc_);pc_+=2;return v;}
    void p8(u8 v){w8(--sp_,v);}void p16(u16 v){p8(v&0xff);p8(v>>8);}u8 q8(){return r8(sp_++);}u16 q16(){u16 h=q8();return static_cast<u16>((h<<8)|q8());}
    void nz8(u8 v);void nz16(u16 v);u8 add8(u8 a,u8 b,u8 c);u8 sub8(u8 a,u8 b,u8 c);u16 add16(u16 a,u16 b);u16 sub16(u16 a,u16 b);
    u8 unary(u8 op,u8 v,bool& store);bool cond(u8 n)const;u16 ea(int mode);u8 opd8(int mode,u16& a);u16 opd16(int mode,u16& a);
    int groupA(u8 op,int mode);int groupB(u8 op,int mode);int service();void pushAll();
    void* bus_context_;ReadCallback read_cb_;WriteCallback write_cb_;u8 a_,b_,cc_;u16 x_,sp_,pc_;bool irq_,internal_irq_,nmi_,wai_,sleep_,irq_defer_;u16 internal_irq_vector_;u64 cycles_,unsupported_opcodes_;
};
}
