#include "M6801U4.h"
#include "../core/Bus.h"
#include <algorithm>

namespace board_bubblebobble {

// MC6801/6803 cycle table. The U4 uses the 6803-compatible instruction core;
// its external 4 MHz crystal is divided by four internally.
const u8 M6801U4::cycles_[256] = {
 4,2,4,4,3,3,2,2,3,3,2,2,2,2,2,2,
 2,2,4,4,4,4,2,2,4,2,4,2,4,4,4,4,
 3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,
 3,3,4,4,3,3,3,3,5,5,3,10,4,10,9,12,
 2,4,4,2,2,4,2,2,2,2,2,4,2,2,4,2,
 2,4,4,2,2,4,2,2,2,2,2,4,2,2,4,2,
 6,4,4,6,6,4,6,6,6,6,6,4,6,6,3,6,
 6,4,4,6,6,4,6,6,6,6,6,4,6,6,3,6,
 2,2,2,4,2,2,2,4,2,2,2,2,4,6,3,4,
 3,3,3,5,3,3,3,3,3,3,3,3,5,5,4,4,
 4,4,4,6,4,4,4,4,4,4,4,4,6,6,5,5,
 4,4,4,6,4,4,4,4,4,4,4,4,6,6,5,5,
 2,2,2,4,2,2,2,4,2,2,2,2,3,4,3,4,
 3,3,3,5,3,3,3,3,3,3,3,3,4,4,4,4,
 4,4,4,6,4,4,4,4,4,4,4,4,5,5,5,5,
 4,4,4,6,4,4,4,4,4,4,4,4,5,5,5,5
};

M6801U4::M6801U4():board_(0),pc_(0),sp_(0),x_(0),a_(0),b_(0),cc_(0xd0),
    wai_(false),reset_asserted_(false),irq1_line_(false),irq_delay_(0),
    total_cycles_(0),instructions_executed_(0),illegal_opcodes_(0),
    last_illegal_pc_(0),last_illegal_opcode_(0),p3csr_(0),p3_in_latch_(0),
    p3_latched_(false),pending_isf_clear_(false),is3_state_(false),
    tcsr_(0),pending_tcsr_(0),ram_ctrl_(0x40),rmcr_(0),trcsr_(0x20),rdr_(0),tdr_(0),
    tcr2_(0),tsr_(0),pending_tsr_(0),counter_high_latch_(0),counter_ext_(0),
    next_overflow_ext_(0xffffu),input_capture_(0) {
    rom_.fill(0xff);
    reset();
}

bool M6801U4::installROM(const std::vector<u8>& r){
    if(r.size()!=rom_.size()) return false;
    std::copy(r.begin(),r.end(),rom_.begin());
    return true;
}

void M6801U4::resetCore(bool powerOn){
    // MC6801U4 reset does not erase its internal RAM. Only the emulator's
    // machine-level power reset initializes RAM; /SEQRES pulses preserve it.
    if(powerOn){
        ram_.fill(0);
        total_cycles_=0;
        instructions_executed_=0;
        illegal_opcodes_=0;
        last_illegal_pc_=0;
        last_illegal_opcode_=0;
    }
    pc_=0; sp_=0; x_=0; a_=0; b_=0; cc_=0xd0; // bits 7/6 high, IRQ masked
    wai_=false; irq_delay_=0;
    // IRQ1 is an external pin driven directly by screen VBLANK. A /RESET pulse
    // resets CPU internals but does not make that external electrical level vanish.
    if(powerOn)irq1_line_=false;
    port_ddr_.fill(0); port_data_.fill(0); p3csr_=0; p3_in_latch_=0;
    p3_latched_=false; pending_isf_clear_=false; is3_state_=false;
    tcsr_=0; pending_tcsr_=0; ram_ctrl_|=0x40; rmcr_=0; trcsr_=0x20; rdr_=0; tdr_=0;
    tcr2_=0; tsr_=0; pending_tsr_=0; counter_high_latch_=0; counter_ext_=0;
    // MAME's MC6801U4 starts OC1/primary at FFFF on reset. The two U4-only
    // extra compare registers are initialized to 0000 at device start and are
    // not cleared by subsequent /RESET pulses, so preserve them here.
    output_compare_[0]=0xffff;
    if(powerOn){output_compare_[1]=0x0000;output_compare_[2]=0x0000;}
    for(unsigned i=0;i<3;++i){
        next_compare_ext_[i]=output_compare_[i];
        if(next_compare_ext_[i]<=counter_ext_)next_compare_ext_[i]+=0x10000u;
    }
    next_overflow_ext_=0xffffu;
    input_capture_=0;
    pc_=read16(0xfffe);
}

void M6801U4::reset(){
    reset_asserted_=false;
    resetCore(true);
}

void M6801U4::setReset(bool asserted){
    if(asserted && !reset_asserted_){
        resetCore(false);
        reset_asserted_=true;
    }else if(!asserted && reset_asserted_){
        reset_asserted_=false;
    }
}

u8 M6801U4::fetch8(){u8 v=read8(pc_);pc_=u16(pc_+1);return v;}
u16 M6801U4::fetch16(){u16 v=u16(fetch8())<<8;return u16(v|fetch8());}
u16 M6801U4::read16(u16 a){return u16(u16(read8(a))<<8)|read8(u16(a+1));}
void M6801U4::write16(u16 a,u16 v){write8(a,u8(v>>8));write8(u16(a+1),u8(v));}
void M6801U4::push8(u8 v){write8(sp_,v);sp_=u16(sp_-1);}
void M6801U4::push16(u16 v){push8(u8(v));push8(u8(v>>8));}
u8 M6801U4::pull8(){sp_=u16(sp_+1);return read8(sp_);}
u16 M6801U4::pull16(){u16 h=pull8();return u16((h<<8)|pull8());}

u8 M6801U4::read8(u16 a){
    if(a<=0x001d) return readIo(u8(a));
    if(a>=0x0040 && a<=0x00ff) return ram_[a-0x0040];
    if(a>=0xf000) return rom_[a-0xf000];
    return 0xff;
}
void M6801U4::write8(u16 a,u8 v){
    if(a<=0x001d){writeIo(u8(a),v);return;}
    if(a>=0x0040 && a<=0x00ff){ram_[a-0x0040]=v;return;}
}

u8 M6801U4::readPort(unsigned n){
    const u8 ddr=port_ddr_[n];
    u8 ext=0xff;
    if(board_){
        if(n==0) ext=board_->mcuReadP1();
        else if(n==2) ext=board_->mcuReadP3();
    }
    if(n==2){
        if(pending_isf_clear_){p3csr_&=u8(~0x80u);pending_isf_clear_=false;}
        u8 v=((p3csr_&0x08)||ddr==0xff)?port_data_[2]:u8((ext&~ddr)|(port_data_[2]&ddr));
        p3_latched_=false;
        return v;
    }
    return ddr==0xff?port_data_[n]:u8((ext&~ddr)|(port_data_[n]&ddr));
}
void M6801U4::updatePortOutput(unsigned n){
    if(!board_) return;
    u8 pins=u8((port_data_[n]&port_ddr_[n])|u8(~port_ddr_[n]));
    if(n==0) board_->mcuWriteP1(pins);
    else if(n==1){pins&=0x1f;if(board_->mcuWriteP2(pins)) pulseIS3();}
    else if(n==2) board_->mcuWriteP3(pins);
    else if(n==3) board_->mcuWriteP4(pins);
}
void M6801U4::writePort(unsigned n,u8 v){port_data_[n]=v;updatePortOutput(n);}

u8 M6801U4::readIo(u8 a){
    switch(a){
    case 0x00:case 0x01:case 0x04:case 0x05:return 0xff;
    case 0x02:return readPort(0);case 0x03:return readPort(1);case 0x06:return readPort(2);case 0x07:return readPort(3);
    case 0x08:pending_tcsr_=0;return tcsr_;
    case 0x09:if(!(pending_tcsr_&0x20))tcsr_&=u8(~0x20u);return u8((counter_ext_>>8)&0xff);
    case 0x0a:return u8(counter_ext_);
    case 0x0b:return u8(output_compare_[0]>>8);case 0x0c:return u8(output_compare_[0]);
    case 0x0d:if(!(pending_tcsr_&0x80))tcsr_&=u8(~0x80u);return u8(input_capture_>>8);case 0x0e:return u8(input_capture_);
    case 0x0f:if(p3csr_&0x80)pending_isf_clear_=true;return p3csr_;
    case 0x10:return rmcr_;case 0x11:return trcsr_;case 0x12:return rdr_;
    case 0x14:return u8(ram_ctrl_|0x3f);
    case 0x15:if(!(pending_tcsr_&0x20))tcsr_&=u8(~0x20u);return u8((counter_ext_>>8)&0xff);
    case 0x16:return u8(counter_ext_);
    case 0x17:return 0xff; // TCR1 is not yet documented by MAME for U4
    case 0x18:return u8(tcr2_|0x03);
    case 0x19:pending_tcsr_&=u8(~(0x80|0x40|0x20));pending_tsr_=0;return u8(tsr_|0x03|((tcsr_&0x80)?0x40:0)|((tcsr_&0x20)?0x04:0)|((tcsr_&0x40)?0x08:0));
    case 0x1a:return u8(output_compare_[1]>>8);case 0x1b:return u8(output_compare_[1]);
    case 0x1c:return u8(output_compare_[2]>>8);case 0x1d:return u8(output_compare_[2]);
    default:return 0xff;
    }
}
void M6801U4::rescheduleCompare(unsigned i){
    const u64 base=counter_ext_&~u64(0xffff);u64 t=base+output_compare_[i];if(t<=counter_ext_)t+=0x10000u;next_compare_ext_[i]=t;
}
void M6801U4::writeIo(u8 a,u8 v){
    switch(a){
    case 0x00:port_ddr_[0]=v;updatePortOutput(0);break;case 0x01:port_ddr_[1]=v;updatePortOutput(1);break;
    case 0x02:writePort(0,v);break;case 0x03:writePort(1,v);break;
    case 0x04:port_ddr_[2]=v;updatePortOutput(2);break;case 0x05:port_ddr_[3]=v;updatePortOutput(3);break;
    case 0x06:if(pending_isf_clear_){p3csr_&=u8(~0x80u);pending_isf_clear_=false;}writePort(2,v);break;case 0x07:writePort(3,v);break;
    case 0x08:tcsr_=u8((tcsr_&0xe0)|(v&0x1f));pending_tcsr_&=tcsr_;break;
    case 0x09:counter_high_latch_=v;counter_ext_=(counter_ext_&~u64(0xffff))|0xfff8u;break;
    case 0x0a:counter_ext_=(counter_ext_&~u64(0xffff))|(u16(counter_high_latch_)<<8)|v;for(unsigned i=0;i<3;++i)rescheduleCompare(i);next_overflow_ext_=(counter_ext_&~u64(0xffff))+0xffffu;if(next_overflow_ext_<=counter_ext_)next_overflow_ext_+=0x10000u;break;
    case 0x0b:if(!(pending_tcsr_&0x40))tcsr_&=u8(~0x40u);output_compare_[0]=u16((u16(v)<<8)|(output_compare_[0]&0xff));rescheduleCompare(0);break;
    case 0x0c:if(!(pending_tcsr_&0x40))tcsr_&=u8(~0x40u);output_compare_[0]=u16((output_compare_[0]&0xff00)|v);rescheduleCompare(0);break;
    case 0x0f:p3csr_=v;break;case 0x10:rmcr_=v;break;case 0x11:trcsr_=u8((trcsr_&0xe0)|(v&0x1f));break;case 0x13:tdr_=v;trcsr_&=u8(~0x20u);break;
    case 0x14:ram_ctrl_=v;break;
    case 0x15:counter_high_latch_=v;counter_ext_=(counter_ext_&~u64(0xffff))|0xfff8u;break;
    case 0x16:
        counter_ext_=(counter_ext_&~u64(0xffff))|(u16(counter_high_latch_)<<8)|v;
        for(unsigned i=0;i<3;++i) rescheduleCompare(i);
        next_overflow_ext_=(counter_ext_&~u64(0xffff))+0xffffu;
        if(next_overflow_ext_<=counter_ext_) next_overflow_ext_+=0x10000u;
        break;
    case 0x17:break;case 0x18:tcr2_=v&0xfc;break;
    case 0x1a:if(!(pending_tsr_&0x10))tsr_&=u8(~0x10u);output_compare_[1]=u16((u16(v)<<8)|(output_compare_[1]&0xff));rescheduleCompare(1);break;
    case 0x1b:if(!(pending_tsr_&0x10))tsr_&=u8(~0x10u);output_compare_[1]=u16((output_compare_[1]&0xff00)|v);rescheduleCompare(1);break;
    case 0x1c:if(!(pending_tsr_&0x20))tsr_&=u8(~0x20u);output_compare_[2]=u16((u16(v)<<8)|(output_compare_[2]&0xff));rescheduleCompare(2);break;
    case 0x1d:if(!(pending_tsr_&0x20))tsr_&=u8(~0x20u);output_compare_[2]=u16((output_compare_[2]&0xff00)|v);rescheduleCompare(2);break;
    default:break;
    }
}

void M6801U4::pulseIS3(){
    if(!is3_state_){
        if(!p3_latched_&&(p3csr_&0x08)){
            const u8 ddr=port_ddr_[2];const u8 ext=board_?board_->mcuReadP3():0xff;
            port_data_[2]=u8((ext&~ddr)|(port_data_[2]&ddr));p3_latched_=true;p3csr_|=0x80;
        }
    }
    is3_state_=true;is3_state_=false;
}

void M6801U4::setNZ8(u8 v){cc_&=u8(~(N|Z));if(v&0x80)cc_|=N;if(!v)cc_|=Z;}
void M6801U4::setNZ16(u16 v){cc_&=u8(~(N|Z));if(v&0x8000)cc_|=N;if(!v)cc_|=Z;}
void M6801U4::setLogic8(u8 v){cc_&=u8(~(N|Z|V));setNZ8(v);}
void M6801U4::setLogic16(u16 v){cc_&=u8(~(N|Z|V));setNZ16(v);}

u8 M6801U4::add8(u8 lhs,u8 rhs,u8 carry,bool half){
    const u16 r=u16(lhs)+rhs+carry;cc_&=u8(~(N|Z|V|C|(half?H:0)));
    const u8 rv=u8(r);if(rv&0x80)cc_|=N;if(!rv)cc_|=Z;if((~(lhs^rhs)&(lhs^rv)&0x80)!=0)cc_|=V;if(r&0x100)cc_|=C;if(half&&((lhs^rhs^rv)&0x10))cc_|=H;return rv;
}
u8 M6801U4::sub8(u8 lhs,u8 rhs,u8 carry){
    const u16 sub=u16(rhs)+carry;const u16 r=u16(lhs)-sub;cc_&=u8(~(N|Z|V|C));const u8 rv=u8(r);
    if(rv&0x80) cc_|=N;
    if(!rv) cc_|=Z;
    if(((lhs^rhs)&(lhs^rv)&0x80)!=0) cc_|=V;
    if(sub>lhs) cc_|=C;
    return rv;
}
u16 M6801U4::add16(u16 lhs,u16 rhs){const u32 r=u32(lhs)+rhs;cc_&=u8(~(N|Z|V|C));u16 rv=u16(r);if(rv&0x8000)cc_|=N;if(!rv)cc_|=Z;if((~(lhs^rhs)&(lhs^rv)&0x8000)!=0)cc_|=V;if(r&0x10000)cc_|=C;return rv;}
u16 M6801U4::sub16(u16 lhs,u16 rhs){const u32 r=u32(lhs)-rhs;cc_&=u8(~(N|Z|V|C));u16 rv=u16(r);if(rv&0x8000)cc_|=N;if(!rv)cc_|=Z;if(((lhs^rhs)&(lhs^rv)&0x8000)!=0)cc_|=V;if(lhs<rhs)cc_|=C;return rv;}

u8 M6801U4::unary(u8 op,u8 v){
    const u8 old=v,cin=(cc_&C)?1:0;u16 r;
    switch(op&0x0f){
    case 0x0:r=u16(0)-old;cc_&=u8(~(N|Z|V|C));v=u8(r);if(v&0x80)cc_|=N;if(!v)cc_|=Z;if(old==0x80)cc_|=V;if(old!=0)cc_|=C;break;
    case 0x3:v=u8(~old);cc_&=u8(~(N|Z|V));setNZ8(v);cc_|=C;break;
    case 0x4:cc_&=u8(~(N|Z|V|C));if(old&1)cc_|=C;v=u8(old>>1);if(!v)cc_|=Z;if(cc_&C)cc_|=V;break;
    case 0x6:cc_&=u8(~(N|Z|V|C));if(old&1)cc_|=C;v=u8((old>>1)|(cin<<7));setNZ8(v);if(bool(cc_&N)!=bool(cc_&C))cc_|=V;break;
    case 0x7:cc_&=u8(~(N|Z|V|C));if(old&1)cc_|=C;v=u8((old>>1)|(old&0x80));setNZ8(v);if(bool(cc_&N)!=bool(cc_&C))cc_|=V;break;
    case 0x8:r=u16(old)<<1;cc_&=u8(~(N|Z|V|C));v=u8(r);if(v&0x80)cc_|=N;if(!v)cc_|=Z;if(r&0x100)cc_|=C;if(bool(cc_&N)!=bool(cc_&C))cc_|=V;break;
    case 0x9:r=(u16(old)<<1)|cin;cc_&=u8(~(N|Z|V|C));v=u8(r);if(v&0x80)cc_|=N;if(!v)cc_|=Z;if(r&0x100)cc_|=C;if(bool(cc_&N)!=bool(cc_&C))cc_|=V;break;
    case 0xa:v=u8(old-1);cc_&=u8(~(N|Z|V));setNZ8(v);if(v==0x7f)cc_|=V;break;
    case 0xc:v=u8(old+1);cc_&=u8(~(N|Z|V));setNZ8(v);if(v==0x80)cc_|=V;break;
    case 0xd:cc_&=u8(~(N|Z|V|C));setNZ8(old);v=old;break;
    case 0xf:v=0;cc_&=u8(~(N|Z|V|C));cc_|=Z;break;
    default:break;
    }
    return v;
}

void M6801U4::branch(bool t){const int off=int(static_cast<signed char>(fetch8()));if(t)pc_=u16(pc_+off);}
u16 M6801U4::groupEA(unsigned mode){if(mode==1)return fetch8();if(mode==2)return u16(x_+fetch8());if(mode==3)return fetch16();return pc_;}
u8 M6801U4::groupRead8(unsigned mode,u16& ea){if(mode==0){ea=pc_;return fetch8();}ea=groupEA(mode);return read8(ea);}
u16 M6801U4::groupRead16(unsigned mode,u16& ea){if(mode==0){ea=pc_;return fetch16();}ea=groupEA(mode);return read16(ea);}

void M6801U4::execAGroup(u8 op){
    const unsigned mode=(op>>4)-8,lo=op&0x0f;u16 ea=0;u8 t8;u16 t16;
    switch(lo){
    case 0x0:t8=groupRead8(mode,ea);a_=sub8(a_,t8,0);break;case 0x1:t8=groupRead8(mode,ea);{u8 old=a_;(void)sub8(old,t8,0);}break;case 0x2:t8=groupRead8(mode,ea);a_=sub8(a_,t8,(cc_&C)?1:0);break;
    case 0x3:t16=groupRead16(mode,ea);{u16 d=u16((u16(a_)<<8)|b_);d=sub16(d,t16);a_=u8(d>>8);b_=u8(d);}break;
    case 0x4:t8=groupRead8(mode,ea);a_&=t8;setLogic8(a_);break;case 0x5:t8=groupRead8(mode,ea);setLogic8(u8(a_&t8));break;case 0x6:a_=groupRead8(mode,ea);setLogic8(a_);break;
    case 0x7:
        if(mode){ea=groupEA(mode);}else{ea=pc_;pc_=u16(pc_+1);}
        setLogic8(a_);write8(ea,a_);break;
    case 0x8:t8=groupRead8(mode,ea);a_^=t8;setLogic8(a_);break;case 0x9:t8=groupRead8(mode,ea);a_=add8(a_,t8,(cc_&C)?1:0,true);break;case 0xa:t8=groupRead8(mode,ea);a_|=t8;setLogic8(a_);break;case 0xb:t8=groupRead8(mode,ea);a_=add8(a_,t8,0,true);break;
    case 0xc:t16=groupRead16(mode,ea);{u16 old=x_;(void)sub16(old,t16);}break;
    case 0xd:if(op==0x8d){const int off=int(static_cast<signed char>(fetch8()));push16(pc_);pc_=u16(pc_+off);}else if(mode){ea=groupEA(mode);push16(pc_);pc_=ea;}break;
    case 0xe:t16=groupRead16(mode,ea);sp_=t16;setLogic16(sp_);break;
    case 0xf:
        if(mode){ea=groupEA(mode);}else{ea=pc_;pc_=u16(pc_+2);}
        setLogic16(sp_);write16(ea,sp_);break;
    }
}
void M6801U4::execBGroup(u8 op){
    const unsigned mode=(op>>4)-12,lo=op&0x0f;u16 ea=0;u8 t8;u16 t16;
    switch(lo){
    case 0x0:t8=groupRead8(mode,ea);b_=sub8(b_,t8,0);break;case 0x1:t8=groupRead8(mode,ea);{u8 old=b_;(void)sub8(old,t8,0);}break;case 0x2:t8=groupRead8(mode,ea);b_=sub8(b_,t8,(cc_&C)?1:0);break;
    case 0x3:t16=groupRead16(mode,ea);{u16 d=u16((u16(a_)<<8)|b_);d=add16(d,t16);a_=u8(d>>8);b_=u8(d);}break;
    case 0x4:t8=groupRead8(mode,ea);b_&=t8;setLogic8(b_);break;case 0x5:t8=groupRead8(mode,ea);setLogic8(u8(b_&t8));break;case 0x6:b_=groupRead8(mode,ea);setLogic8(b_);break;
    case 0x7:
        if(mode){ea=groupEA(mode);}else{ea=pc_;pc_=u16(pc_+1);}
        setLogic8(b_);write8(ea,b_);break;
    case 0x8:t8=groupRead8(mode,ea);b_^=t8;setLogic8(b_);break;case 0x9:t8=groupRead8(mode,ea);b_=add8(b_,t8,(cc_&C)?1:0,true);break;case 0xa:t8=groupRead8(mode,ea);b_|=t8;setLogic8(b_);break;case 0xb:t8=groupRead8(mode,ea);b_=add8(b_,t8,0,true);break;
    case 0xc:t16=groupRead16(mode,ea);a_=u8(t16>>8);b_=u8(t16);setLogic16(t16);break;
    case 0xd:{
        if(mode){ea=groupEA(mode);}else{ea=pc_;pc_=u16(pc_+2);}
        const u16 d=u16((u16(a_)<<8)|b_);setLogic16(d);write16(ea,d);break;
    }
    case 0xe:t16=groupRead16(mode,ea);x_=t16;setLogic16(x_);break;
    case 0xf:
        if(mode){ea=groupEA(mode);}else{ea=pc_;pc_=u16(pc_+2);}
        setLogic16(x_);write16(ea,x_);break;
    }
}

int M6801U4::takeInterrupt(u16 vector,bool stacked){
    if(!stacked){push16(pc_);push16(x_);push8(a_);push8(b_);push8(cc_);}wai_=false;cc_|=I;pc_=read16(vector);return stacked?4:12;
}
void M6801U4::updateTimerIrqFlags(){}
int M6801U4::checkInterrupts(){
    if(cc_&I)return 0;
    if(irq1_line_)return takeInterrupt(0xfff8,wai_);
    if((tcsr_&(0x10|0x80))==(0x10|0x80) || (tcr2_&tsr_&0x80))return takeInterrupt(0xfff6,wai_);
    if((tcsr_&(0x08|0x40))==(0x08|0x40) || (tcr2_&tsr_&(0x10|0x20)))return takeInterrupt(0xfff4,wai_);
    if((tcsr_&(0x04|0x20))==(0x04|0x20))return takeInterrupt(0xfff2,wai_);
    if(((trcsr_&0x90)==0x90)||((trcsr_&0x50)==0x50)||((trcsr_&0x24)==0x24))return takeInterrupt(0xfff0,wai_);
    return 0;
}

void M6801U4::advanceTimers(int cycles){
    if(cycles<=0) return;
    counter_ext_+=unsigned(cycles);
    for(unsigned i=0;i<3;++i){while(counter_ext_>=next_compare_ext_[i]){if(i==0){tcsr_|=0x40;pending_tcsr_|=0x40;}else{const u8 f=i==1?0x10:0x20;tsr_|=f;pending_tsr_|=f;}next_compare_ext_[i]+=0x10000u;}}
    while(counter_ext_>=next_overflow_ext_){tcsr_|=0x20;pending_tcsr_|=0x20;next_overflow_ext_+=0x10000u;}
}

bool M6801U4::isLegalOpcode(u8 op) const {
    if(op>=0x80) return true;
    if(op>=0x60){
        const u8 lo=op&0x0f;
        return lo==0x0 || lo==0x3 || lo==0x4 || lo==0x6 || lo==0x7 ||
               lo==0x8 || lo==0x9 || lo==0x0a || lo==0x0c || lo==0x0d ||
               lo==0x0e || lo==0x0f;
    }
    if(op>=0x40){
        const u8 lo=op&0x0f;
        return lo==0x0 || lo==0x3 || lo==0x4 || lo==0x6 || lo==0x7 ||
               lo==0x8 || lo==0x9 || lo==0x0a || lo==0x0c || lo==0x0d ||
               lo==0x0f;
    }
    if(op>=0x20) return true;
    switch(op){
    case 0x01: case 0x04: case 0x05: case 0x06: case 0x07:
    case 0x08: case 0x09: case 0x0a: case 0x0b: case 0x0c:
    case 0x0d: case 0x0e: case 0x0f: case 0x10: case 0x11:
    case 0x16: case 0x17: case 0x19: case 0x1b:
        return true;
    default:
        return false;
    }
}

void M6801U4::noteIllegal(u16 pc,u8 op){
    ++illegal_opcodes_;
    last_illegal_pc_=pc;
    last_illegal_opcode_=op;
}

int M6801U4::executeOpcode(u8 op){
    if(!isLegalOpcode(op)){
        noteIllegal(u16(pc_-1),op);
        return cycles_[op];
    }
    if(op>=0x80&&op<=0xbf){execAGroup(op);return cycles_[op];}
    if(op>=0xc0){execBGroup(op);return cycles_[op];}
    if(op>=0x40&&op<=0x5f){u8& r=(op<0x50)?a_:b_;const u8 lo=op&0xf;if(lo==0||lo==3||lo==4||lo==6||lo==7||lo==8||lo==9||lo==0xa||lo==0xc||lo==0xd||lo==0xf)r=unary(op,r);return cycles_[op];}
    if(op>=0x60&&op<=0x7f){const u8 lo=op&0xf;u16 ea=(op<0x70)?u16(x_+fetch8()):fetch16();if(lo==0xe){pc_=ea;return cycles_[op];}if(lo==0||lo==3||lo==4||lo==6||lo==7||lo==8||lo==9||lo==0xa||lo==0xc||lo==0xd||lo==0xf){u8 v=read8(ea);v=unary(op,v);if(lo!=0xd)write8(ea,v);}return cycles_[op];}
    switch(op){
    case 0x01:break;
    case 0x04:{u16 d=u16((u16(a_)<<8)|b_);cc_&=u8(~(N|Z|V|C));if(d&1)cc_|=C;d>>=1;if(!d)cc_|=Z;if(bool(cc_&N)!=bool(cc_&C))cc_|=V;a_=u8(d>>8);b_=u8(d);break;}
    case 0x05:{u16 d=u16((u16(a_)<<8)|b_);u16 old=d;u32 r=u32(d)<<1;cc_&=u8(~(N|Z|V|C));d=u16(r);if(d&0x8000)cc_|=N;if(!d)cc_|=Z;if((~(old^old)&(old^d)&0x8000)!=0)cc_|=V;if(r&0x10000)cc_|=C;a_=u8(d>>8);b_=u8(d);break;}
    case 0x06:cc_=a_;irq_delay_=1;break;
    case 0x07:a_=cc_;break;case 0x08:++x_;cc_&=u8(~Z);if(!x_)cc_|=Z;break;case 0x09:--x_;cc_&=u8(~Z);if(!x_)cc_|=Z;break;
    case 0x0a:cc_&=u8(~V);break;case 0x0b:cc_|=V;break;case 0x0c:cc_&=u8(~C);break;case 0x0d:cc_|=C;break;
    case 0x0e:{const bool wasMasked=(cc_&I)!=0;cc_&=u8(~I);if(wasMasked)irq_delay_=1;break;}
    case 0x0f:cc_|=I;break;
    case 0x10:a_=sub8(a_,b_,0);break;case 0x11:{u8 old=a_;(void)sub8(old,b_,0);break;}case 0x16:b_=a_;setLogic8(b_);break;case 0x17:a_=b_;setLogic8(a_);break;
    case 0x19:{u8 msn=a_&0xf0,lsn=a_&0x0f;u16 adj=0;if(lsn>9||(cc_&H))adj|=0x06;if((msn>0x80&&lsn>9)||msn>0x90||(cc_&C))adj|=0x60;u16 r=u16(a_)+adj;const bool oldC=cc_&C;cc_&=u8(~(N|Z|V|C));if(oldC)cc_|=C;a_=u8(r);setNZ8(a_);if(r&0x100)cc_|=C;break;}
    case 0x1b:a_=add8(a_,b_,0,true);break;
    case 0x20:branch(true);break;case 0x21:branch(false);break;case 0x22:branch(!(cc_&(C|Z)));break;case 0x23:branch(cc_&(C|Z));break;case 0x24:branch(!(cc_&C));break;case 0x25:branch(cc_&C);break;case 0x26:branch(!(cc_&Z));break;case 0x27:branch(cc_&Z);break;
    case 0x28:branch(!(cc_&V));break;case 0x29:branch(cc_&V);break;case 0x2a:branch(!(cc_&N));break;case 0x2b:branch(cc_&N);break;case 0x2c:branch(bool(cc_&N)==bool(cc_&V));break;case 0x2d:branch(bool(cc_&N)!=bool(cc_&V));break;case 0x2e:branch(!(cc_&Z)&&(bool(cc_&N)==bool(cc_&V)));break;case 0x2f:branch((cc_&Z)||(bool(cc_&N)!=bool(cc_&V)));break;
    case 0x30:x_=u16(sp_+1);break;case 0x31:++sp_;break;case 0x32:a_=pull8();break;case 0x33:b_=pull8();break;case 0x34:--sp_;break;case 0x35:sp_=u16(x_-1);break;case 0x36:push8(a_);break;case 0x37:push8(b_);break;case 0x38:x_=pull16();break;case 0x39:pc_=pull16();break;case 0x3a:x_=u16(x_+b_);break;
    case 0x3b:cc_=pull8();b_=pull8();a_=pull8();x_=pull16();pc_=pull16();break;case 0x3c:push16(x_);break;case 0x3d:{u16 d=u16(a_)*b_;cc_&=u8(~C);if(d&0x80)cc_|=C;a_=u8(d>>8);b_=u8(d);break;}
    case 0x3e:wai_=true;push16(pc_);push16(x_);push8(a_);push8(b_);push8(cc_);break;case 0x3f:push16(pc_);push16(x_);push8(a_);push8(b_);push8(cc_);cc_|=I;pc_=read16(0xfffa);break;
    default:break;
    }
    return cycles_[op];
}

int M6801U4::step(){
    if(reset_asserted_) return 0;

    int n=0;
    if(irq_delay_>0){
        --irq_delay_;
    }else{
        n=checkInterrupts();
        if(n){
            advanceTimers(n);
            total_cycles_+=unsigned(n);
            return n;
        }
    }

    if(wai_){
        advanceTimers(1);
        ++total_cycles_;
        return 1;
    }

    const u8 op=fetch8();
    ++instructions_executed_;
    n=executeOpcode(op);
    if(n<=0) n=1;
    advanceTimers(n);
    total_cycles_+=unsigned(n);
    return n;
}

} // namespace board_bubblebobble
