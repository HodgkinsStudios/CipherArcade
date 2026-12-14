#pragma once
// Created by Jacob Hodgkins
#include <cstdint>
#include <functional>

class Jungler_Z80 {
public:
    using Read8 = std::function<std::uint8_t(std::uint16_t)>;
    using Write8 = std::function<void(std::uint16_t,std::uint8_t)>;
    using In8 = std::function<std::uint8_t(std::uint16_t)>;
    using Out8 = std::function<void(std::uint16_t,std::uint8_t)>;

    void connect(Read8 rd, Write8 wr, In8 in, Out8 out);
    void reset();
    int step();
    void setIRQ(bool v) { irq_ = v; if(!v) irq_hold_once_=false; }
    void pulseIRQ() { irq_=true; irq_hold_once_=true; }
    void pulseNMI() { nmi_pending_ = true; }

    std::uint16_t pc() const { return pc_; }
    std::uint16_t sp() const { return sp_; }
    std::uint64_t cycles() const { return total_cycles_; }
    bool halted() const { return halted_; }
    std::uint8_t a() const { return a_; }
    std::uint8_t f() const { return f_; }
    std::uint8_t r() const { return r_; }
    bool iff1() const { return iff1_; }
    bool iff2() const { return iff2_; }
    int im() const { return im_; }

private:
    enum : std::uint8_t { C=0x01,N=0x02,PV=0x04,X=0x08,H=0x10,Y=0x20,Z=0x40,S=0x80 };
    Read8 rd_; Write8 wr_; In8 in_; Out8 out_;
    std::uint8_t a_=0,f_=0,b_=0,c_=0,d_=0,e_=0,h_=0,l_=0;
    std::uint8_t a2_=0,f2_=0,b2_=0,c2_=0,d2_=0,e2_=0,h2_=0,l2_=0;
    std::uint16_t ix_=0,iy_=0,sp_=0xffff,pc_=0;
    std::uint8_t i_=0,r_=0;
    bool iff1_=false, iff2_=false, halted_=false, irq_=false, irq_hold_once_=false, nmi_pending_=false;
    int im_=0, ei_delay_=0;
    std::uint64_t total_cycles_=0;

    std::uint8_t mem(std::uint16_t a) const { return rd_ ? rd_(a) : 0xff; }
    void memw(std::uint16_t a,std::uint8_t v) { if (wr_) wr_(a,v); }
    std::uint8_t portIn(std::uint16_t p) { return in_ ? in_(p) : 0xff; }
    void portOut(std::uint16_t p,std::uint8_t v) { if(out_) out_(p,v); }
    std::uint8_t fetch8(); std::uint8_t fetchOp(); std::uint16_t fetch16();
    void push16(std::uint16_t v); std::uint16_t pop16();
    std::uint16_t bc() const { return (std::uint16_t(b_)<<8)|c_; }
    std::uint16_t de() const { return (std::uint16_t(d_)<<8)|e_; }
    std::uint16_t hl() const { return (std::uint16_t(h_)<<8)|l_; }
    void setBC(std::uint16_t v){b_=v>>8;c_=v;}
    void setDE(std::uint16_t v){d_=v>>8;e_=v;}
    void setHL(std::uint16_t v){h_=v>>8;l_=v;}
    bool cond(int y) const;
    static bool parity(std::uint8_t v);
    std::uint8_t sz53(std::uint8_t v) const;
    std::uint8_t inc8(std::uint8_t v); std::uint8_t dec8(std::uint8_t v);
    void alu8(int op,std::uint8_t v);
    std::uint16_t add16(std::uint16_t a,std::uint16_t b);
    std::uint16_t adc16(std::uint16_t a,std::uint16_t b,bool sub);
    void daa();
    int execute(std::uint8_t op,int index_prefix);
    int executeCB(std::uint8_t op,int index_prefix,bool indexed_cb=false,std::int8_t disp=0);
    int executeED(std::uint8_t op);
    std::uint16_t& indexRef(int p){ return p==1?ix_:iy_; }
    std::uint16_t indexValue(int p) const { return p==1?ix_:iy_; }
};
