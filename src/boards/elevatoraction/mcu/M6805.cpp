// Created by Jacob Hodgkins
// Motorola MC68705P5-compatible core for the Taito SJ security MCU.
// Created by Jacob Hodgkins project.
#include "M6805.h"
#include <algorithm>
#include <cstring>

namespace board_elevatoraction {

static const u8 kCycles[256] = {
10,10,10,10,10,10,10,10,10,10,10,10,10,10,10,10,
7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,
4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,
6,4,4,6,6,4,6,6,6,6,6,4,6,6,4,6,
4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,
4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,
7,4,4,7,7,4,7,7,7,7,7,4,7,7,4,7,
6,4,4,6,6,4,6,6,6,6,6,4,6,6,4,6,
9,6,4,11,4,4,4,4,4,4,4,4,4,4,4,4,
4,4,4,4,4,4,4,2,2,2,2,2,2,2,4,2,
2,2,2,2,2,2,2,4,2,2,2,2,4,8,2,4,
4,4,4,4,4,4,4,5,4,4,4,4,3,7,4,5,
5,5,5,5,5,5,5,6,5,5,5,5,4,8,5,6,
6,6,6,6,6,6,6,7,6,6,6,6,5,9,6,7,
5,5,5,5,5,5,5,6,5,5,5,5,4,8,5,6,
4,4,4,4,4,4,4,5,4,4,4,4,3,7,4,5
};

M6805::M6805():rom_(0x800,0xff),timer_divisor_(7),timer_source_(0),timer_mor_(false){ reset(); }
void M6805::loadROM(const std::vector<u8>& r){
    rom_.assign(0x800,0xff);
    std::copy(r.begin(),r.begin()+std::min<std::size_t>(r.size(),0x800),rom_.begin());
    configureTimerFromMOR();
}

void M6805::configureTimerFromMOR(){
    // MC68705P5 mask-option register lives at 0x784.  When TOPT is set the
    // prescaler/source are fixed by the MOR; otherwise TCR programs them.
    const u8 mor=rom_.size()>0x784?rom_[0x784]:0xff;
    timer_mor_=(mor&0x40)!=0;
    timer_divisor_=7;
    timer_source_=0; // CLOCK
    if(timer_mor_){
        timer_divisor_=static_cast<u8>(mor&0x07);
        timer_source_=static_cast<u8>((mor&0x30)>>4);
    }
}

void M6805::setIrq(bool asserted){
    // /INT is edge-latched on the HMOS 6805.  Keeping the physical line
    // separate from the pending latch also makes BIL/BIH observe the pin.
    if(asserted&&!irq_line_)irq_pending_=true;
    irq_line_=asserted;
}

void M6805::syncTimerIrq(){
    timer_irq_=((timer_control_&0x80)!=0)&&((timer_control_&0x40)==0);
}

bool M6805::illegalHmosOpcode(u8 op){
    if(op>=0x30&&op<0x80){
        const u8 lo=op&0x0f;
        return lo==0x01||lo==0x02||lo==0x05||lo==0x0b||lo==0x0e;
    }
    if(op>=0x80&&op<0x90)return op!=0x80&&op!=0x81&&op!=0x83;
    if(op>=0x90&&op<0xa0)return !(op==0x97||op==0x98||op==0x99||op==0x9a||op==0x9b||op==0x9c||op==0x9d||op==0x9f);
    if(op>=0xa0&&op<0xb0)return op==0xa7||op==0xac||op==0xaf;
    return false;
}
void M6805::resetCore(bool cold){
    const u64 keep_cycles=total_cycles_;
    const u64 keep_illegal=illegal_opcodes_;

    if(cold){
        std::memset(ram_,0,sizeof(ram_));
        for(int i=0;i<3;++i)port_latch_[i]=0xff;
    }

    // HMOS device reset clears DDRs but deliberately does not clear the port
    // output latches or internal RAM.  This distinction matters for a watchdog
    // soft reset versus initial power-on construction.
    for(int i=0;i<3;++i){
        if(cold){
            port_ddr_[i]=0;
        }else{
            const bool changed=port_ddr_[i]!=0;
            port_ddr_[i]=0;
            if(changed&&port_write_){
                // Port A is open-drain and therefore releases all pins when
                // DDRA becomes input. Ports B/C retain their output latch data
                // while their drive mask drops, matching the HMOS callback model.
                const u8 pins=(i==0)?0xff:port_latch_[i];
                port_write_(i,pins);
            }
        }
    }

    if(cold)configureTimerFromMOR();
    timer_data_=0xff; timer_control_=0x7f; prescaler_=0x7f; timer_irq_=false;
    // /VPON is externally high on the SJ board, so the MC68705P PCR resolves
    // to FF on reset (software-control bits deasserted).
    pcr_=0xff;
    a_=x_=0; cc_=I; sp_=0x7f; irq_pending_=false;
    if(cold)irq_line_=false;

    if(cold){total_cycles_=0;illegal_opcodes_=0;}
    else{total_cycles_=keep_cycles;illegal_opcodes_=keep_illegal;}

    pc_=static_cast<u16>((read(0x7fe)<<8)|read(0x7ff)); pc_&=0x7ff;
}

void M6805::reset(){resetCore(true);}
void M6805::softReset(){resetCore(false);}

u8 M6805::read(u16 ad){
    ad&=0x7ff;
    if(ad<=2){
        const int p=ad;
        const u8 ext=port_read_?port_read_(p):0xff;
        const u8 val=static_cast<u8>((ext & ~port_ddr_[p]) | (port_latch_[p] & port_ddr_[p]));
        return p==2?static_cast<u8>(val|0xf0):val;
    }
    // MC68705P devices have no port D. DDR registers are write-only and the
    // unused peripheral holes read as an undriven/high bus, not user EPROM.
    if(ad==3 || (ad>=4 && ad<=7) || ad==0x0a || (ad>=0x0c && ad<=0x0f)) return 0xff;
    if(ad==8) return timer_data_;
    if(ad==9) return timer_mor_?static_cast<u8>(timer_control_|0x08):static_cast<u8>(timer_control_&~0x08);
    if(ad==0x0b) return pcr_;
    if(ad>=0x10 && ad<=0x7f) return ram_[ad-0x10];
    return rom_[ad];
}
void M6805::write(u16 ad,u8 v){
    ad&=0x7ff;
    if(ad<=2){ int p=ad; u8 old=port_latch_[p]; port_latch_[p]=v; if(port_write_ && ((old^v)&port_ddr_[p])) port_write_(p,p==0?static_cast<u8>(v|static_cast<u8>(~port_ddr_[p])):v); return; }
    if(ad>=4 && ad<=6){ int p=ad-4; if(p==2) v&=0x0f; if(port_ddr_[p]!=v){port_ddr_[p]=v;if(port_write_)port_write_(p,p==0?static_cast<u8>(port_latch_[p]|static_cast<u8>(~port_ddr_[p])):port_latch_[p]);} return; }
    if(ad==8){timer_data_=v;return;}
    if(ad==9){
        // Exact HMOS timer control semantics.  In mask-option mode TIE is
        // forced high and divisor/source cannot be changed by software.
        if(timer_mor_)v|=0x10;
        else{timer_divisor_=static_cast<u8>(v&0x07);timer_source_=static_cast<u8>((v&0x30)>>4);}
        if(v&0x08)prescaler_=0;
        timer_control_=static_cast<u8>((timer_control_&(v&0x80))|(v&~(0x80|0x08)));
        syncTimerIrq();
        return;
    }
    if(ad==0x0b){
        // The board never supplies programming VPP, so writes can only affect
        // the two software-control bits. /PGE cannot be asserted unless /PLE
        // is asserted, matching the MC68705 programming-control interlock.
        v=static_cast<u8>(v | ((v&0x01)<<1));
        pcr_=static_cast<u8>((pcr_&0xfc)|(v&0x03));
        return;
    }
    if(ad>=0x10 && ad<=0x7f) ram_[ad-0x10]=v;
}
u8 M6805::fetch8(){u8 v=read(pc_);pc_=static_cast<u16>((pc_+1)&0x7ff);return v;}
u16 M6805::fetch16(){u16 h=fetch8();return static_cast<u16>((h<<8)|fetch8());}
u16 M6805::ea(Mode m){
    switch(m){case DIR:return fetch8();case EXT:return fetch16()&0x7ff;case IX2:return static_cast<u16>((x_+fetch16())&0x7ff);case IX1:return static_cast<u16>((x_+fetch8())&0x7ff);case IX:return x_;case IMM:default:return pc_;}
}
u8 M6805::operand(Mode m,u16& address){if(m==IMM){address=pc_;return fetch8();} address=ea(m);return read(address);}
void M6805::push8(u8 v){write(sp_,v); sp_= (sp_==0x60)?0x7f:static_cast<u8>(sp_-1);}
u8 M6805::pull8(){sp_=(sp_==0x7f)?0x60:static_cast<u8>(sp_+1);return read(sp_);}
void M6805::push16(u16 v){push8(static_cast<u8>(v));push8(static_cast<u8>(v>>8));}
u16 M6805::pull16(){u16 h=pull8();return static_cast<u16>((h<<8)|pull8());}
void M6805::setNZ(u8 v){cc_&=static_cast<u8>(~(N|Z));if(v&0x80)cc_|=N;if(v==0)cc_|=Z;}
void M6805::setNZCSub(u8 l,u8 r8,u16 r){cc_&=static_cast<u8>(~(N|Z|C));u8 v=static_cast<u8>(r);if(v&0x80)cc_|=N;if(!v)cc_|=Z;if(r&0x100)cc_|=C;(void)l;(void)r8;}
void M6805::setHNZCAdd(u8 l,u8 r8,u16 r){cc_&=static_cast<u8>(~(H|N|Z|C));u8 v=static_cast<u8>(r);if(((l&0xf)+(r8&0xf))&0x10)cc_|=H;if(v&0x80)cc_|=N;if(!v)cc_|=Z;if(r&0x100)cc_|=C;}
void M6805::serviceInterrupt(u16 vec){push16(pc_);push8(x_);push8(a_);push8(cc_);cc_|=I;pc_=static_cast<u16>((read(vec)<<8)|read(vec+1));pc_&=0x7ff;}

void M6805::timerAdvance(int cycles){
    if(cycles<=0)return;
    // The SJ interface does not drive the external timer input; the HMOS
    // device starts that pin high. CLOCK and CLOCK_TIMER therefore both count
    // internal machine cycles here, while DISABLED and edge-only TIMER do not.
    if(timer_source_>=2)return;
    const unsigned mask=(1u<<timer_divisor_)-1u;
    const unsigned prescale=(static_cast<unsigned>(prescaler_)&mask)+static_cast<unsigned>(cycles);
    const unsigned decrements=prescale>>timer_divisor_;
    const unsigned untilZero=timer_data_?static_cast<unsigned>(timer_data_):256u;
    const bool crossed=untilZero<=decrements;
    prescaler_=static_cast<u8>(prescale&0x7f);
    timer_data_=static_cast<u8>(static_cast<unsigned>(timer_data_)-decrements);
    if(crossed){timer_control_|=0x80;syncTimerIrq();}
}

int M6805::executeRmw(u8 low,Mode mode,bool acc,bool idx){
    u16 ad=0; u8 v=acc?a_:(idx?x_:operand(mode,ad)); u16 r=0;
    switch(low){
        case 0x0:r=static_cast<u16>(0-v);cc_&=~(N|Z|C);if(r&0x100)cc_|=C;v=static_cast<u8>(r);setNZ(v);break;
        case 0x3:v=static_cast<u8>(~v);cc_|=C;setNZ(v);break;
        case 0x4:cc_&=~(N|Z|C);if(v&1)cc_|=C;v>>=1;if(!v)cc_|=Z;break;
        case 0x6:{u8 old=v;v=static_cast<u8>((v>>1)|((cc_&C)?0x80:0));cc_&=~(N|Z|C);if(old&1)cc_|=C;setNZ(v);break;}
        case 0x7:{u8 old=v;v=static_cast<u8>((v>>1)|(v&0x80));cc_&=~(N|Z|C);if(old&1)cc_|=C;setNZ(v);break;}
        case 0x8:r=static_cast<u16>(v)<<1;cc_&=~(N|Z|C);if(r&0x100)cc_|=C;v=static_cast<u8>(r);setNZ(v);break;
        case 0x9:{u8 old=v; r=(static_cast<u16>(v)<<1)|((cc_&C)?1:0);cc_&=~(N|Z|C);if(old&0x80)cc_|=C;v=static_cast<u8>(r);setNZ(v);break;}
        case 0xa:v=static_cast<u8>(v-1);setNZ(v);break;
        case 0xc:v=static_cast<u8>(v+1);setNZ(v);break;
        case 0xd:setNZ(v);return 0;
        case 0xf:v=0;cc_&=~N;cc_|=Z;break;
        default:return 0;
    }
    if(acc)a_=v;else if(idx)x_=v;else write(ad,v); return 0;
}

int M6805::executeAlu(u8 low,Mode mode){
    if(low==0xc){u16 ad=ea(mode);pc_=ad;return 0;}
    if(low==0xd){u16 ad=ea(mode);push16(pc_);pc_=ad;return 0;}
    u16 ad=0;u8 v=operand(mode,ad);u16 r;
    switch(low){
        case 0x0:r=static_cast<u16>(a_)-v;setNZCSub(a_,v,r);a_=static_cast<u8>(r);break;
        case 0x1:r=static_cast<u16>(a_)-v;setNZCSub(a_,v,r);break;
        case 0x2:{u8 c=(cc_&C)?1:0;r=static_cast<u16>(a_)-v-c;setNZCSub(a_,static_cast<u8>(v+c),r);a_=static_cast<u8>(r);break;}
        case 0x3:r=static_cast<u16>(x_)-v;setNZCSub(x_,v,r);break;
        case 0x4:a_&=v;setNZ(a_);break;
        case 0x5:{u8 q=static_cast<u8>(a_&v);setNZ(q);break;}
        case 0x6:a_=v;setNZ(a_);break;
        case 0x7:if(mode!=IMM){write(ad,a_);setNZ(a_);}break;
        case 0x8:a_^=v;setNZ(a_);break;
        case 0x9:{
            const u8 c=(cc_&C)?1:0;
            const u8 old=a_;
            r=static_cast<u16>(old)+static_cast<u16>(v)+c;
            cc_&=static_cast<u8>(~(H|N|Z|C));
            if(((old&0x0f)+(v&0x0f)+c)>0x0f)cc_|=H;
            a_=static_cast<u8>(r);
            if(a_&0x80)cc_|=N;
            if(a_==0)cc_|=Z;
            if(r&0x100)cc_|=C;
            break;
        }
        case 0xa:a_|=v;setNZ(a_);break;
        case 0xb:r=static_cast<u16>(a_)+v;setHNZCAdd(a_,v,r);a_=static_cast<u8>(r);break;
        case 0xe:x_=v;setNZ(x_);break;
        case 0xf:if(mode!=IMM){write(ad,x_);setNZ(x_);}break;
        default:break;
    }return 0;
}

int M6805::step(){
    if(!(cc_&I)){
        // /INT has priority over the timer interrupt on the MC68705.
        if(irq_pending_){irq_pending_=false;serviceInterrupt(0x7fa);timerAdvance(11);total_cycles_+=11;return 11;}
        if(timer_irq_){serviceInterrupt(0x7f8);timerAdvance(11);total_cycles_+=11;return 11;}
    }
    const u8 op=fetch8(); const int cyc=kCycles[op];
    if(illegalHmosOpcode(op)){++illegal_opcodes_;timerAdvance(cyc);total_cycles_+=cyc;return cyc;}
    if(op<0x10){u8 direct=fetch8();u8 rel=fetch8();u8 val=read(direct);int bit=(op>>1)&7;bool set=(val&(1<<bit))!=0;bool cond=(op&1)?!set:set;cc_=(cc_&~C)|(set?C:0);if(cond)pc_=static_cast<u16>((pc_+static_cast<s8>(rel))&0x7ff);}
    else if(op<0x20){u8 direct=fetch8();int bit=(op>>1)&7;u8 val=read(direct);if(op&1)val&=static_cast<u8>(~(1<<bit));else val|=static_cast<u8>(1<<bit);write(direct,val);}
    else if(op<0x30){u8 rel=fetch8();bool c=false;switch((op>>1)&7){case 0:c=true;break;case 1:c=!(cc_&(C|Z));break;case 2:c=!(cc_&C);break;case 3:c=!(cc_&Z);break;case 4:c=!(cc_&H);break;case 5:c=!(cc_&N);break;case 6:c=!(cc_&I);break;case 7:c=irq_line_;break;}if(op&1)c=!c;if(c)pc_=static_cast<u16>((pc_+static_cast<s8>(rel))&0x7ff);}
    else if(op<0x40)executeRmw(op&0xf,DIR,false,false);
    else if(op<0x50)executeRmw(op&0xf,IMM,true,false);
    else if(op<0x60)executeRmw(op&0xf,IMM,false,true);
    else if(op<0x70)executeRmw(op&0xf,IX1,false,false);
    else if(op<0x80)executeRmw(op&0xf,IX,false,false);
    else if(op==0x80){cc_=pull8();a_=pull8();x_=pull8();pc_=pull16()&0x7ff;}
    else if(op==0x81){pc_=pull16()&0x7ff;}
    else if(op==0x83){push16(pc_);push8(x_);push8(a_);push8(cc_);cc_|=I;pc_=static_cast<u16>((read(0x7fc)<<8)|read(0x7fd));pc_&=0x7ff;}
    else if(op==0x97)x_=a_;
    else if(op==0x98)cc_&=~C;
    else if(op==0x99)cc_|=C;
    else if(op==0x9a)cc_&=~I;
    else if(op==0x9b)cc_|=I;
    else if(op==0x9c)sp_=0x7f;
    else if(op==0x9d){}
    else if(op==0x9f)a_=x_;
    else if(op>=0xa0){Mode m=IMM;switch(op>>4){case 0xa:m=IMM;break;case 0xb:m=DIR;break;case 0xc:m=EXT;break;case 0xd:m=IX2;break;case 0xe:m=IX1;break;case 0xf:m=IX;break;}if(op==0xad){u8 rel=fetch8();push16(pc_);pc_=static_cast<u16>((pc_+static_cast<s8>(rel))&0x7ff);}else executeAlu(op&0xf,m);}
    timerAdvance(cyc); total_cycles_+=cyc; return cyc;
}

} // namespace board_elevatoraction
