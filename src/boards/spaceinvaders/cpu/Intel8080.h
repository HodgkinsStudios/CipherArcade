#pragma once
#include "../core/Types.h"
#include "Intel8080Bus.h"
namespace invemu {
struct Intel8080Registers { u8 a,b,c,d,e,h,l,f; u16 sp,pc; };
class Intel8080 {
public:
    explicit Intel8080(Intel8080Bus& bus);
    void reset();
    int step();
    void requestInterrupt(u8 rstOpcode);
    const Intel8080Registers& registers() const { return r_; }
    bool interruptsEnabled() const { return interrupt_enable_; }
    bool halted() const { return halted_; }
    u8 lastOpcode() const { return last_opcode_; }
#ifdef INVEMU_TESTING
    void setRegistersForTesting(const Intel8080Registers& regs);
#endif
private:
    enum { CF=0x01, FIXED=0x02, PF=0x04, AF=0x10, ZF=0x40, SF=0x80 };
    Intel8080Bus& bus_; Intel8080Registers r_;
    bool interrupt_enable_, halted_, interrupt_pending_; u8 pending_opcode_, last_opcode_; int ei_delay_;
    u8 rb(int code); void wb(int code,u8 v); u16 rp(int code) const; void setrp(int code,u16 v);
    u8 fetch8(); u16 fetch16(); void push(u16 v); u16 pop();
    u8 szp(u8 v) const;
    u8 inr(u8 v); u8 dcr(u8 v); void add(u8 v,bool withCarry); void sub(u8 v,bool withBorrow,bool store);
    void ana(u8 v); void xra(u8 v); void ora(u8 v); void cmp(u8 v); void daa(); void dad(u16 v);
    bool condition(int code) const; int doCall(bool take); int doRet(bool take); void rst(int n);
    void normalizeFlags();
};
}
