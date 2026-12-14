#include "HD63701.h"

namespace board_pacland {
HD63701::HD63701():bus_(0),pc_(0),sp_(0),x_(0),a_(0),b_(0),cc_(0xd0),timer_(0),output_compare_(0xffff),input_capture_(0),irq_(false),reset_line_(false),wai_(false),slp_(false),port2_written_(false),pending_tcsr_(0),irq_delay_(0),trap_count_(0){iram_.fill(0);regs_.fill(0);}
void HD63701::reset(){pc_=0;sp_=x_=0;a_=b_=0;cc_=0xd0;timer_=0;output_compare_=0xffff;input_capture_=0;wai_=slp_=false;port2_written_=false;pending_tcsr_=0;irq_delay_=0;trap_count_=0;regs_.fill(0);iram_.fill(0);regs_[0x11]=0x20;regs_[0x14]=0x40;pc_=rd16(0xfffe);}
void HD63701::setReset(bool v){
    // RESET is edge-acted on assertion, then the CPU remains held until the
    // board releases the line. Pac-Land's CUS34A drives the 63701 this way.
    if(v&&!reset_line_){reset_line_=true;reset();}
    else if(!v&&reset_line_)reset_line_=false;
}
u8 HD63701::internalRead(u8 q){
    if(q>=0x80)return iram_[q-0x80];
    if(q>=0x20)return 0xff;
    switch(q){
        case 0: case 1: return regs_[q];
        case 2:{const u8 ext=bus_?bus_->read63701Port1():0xff;return (u8)((regs_[2]&regs_[0])|(ext&~regs_[0]));}
        case 3:{const u8 ext=bus_?bus_->read63701Port2():0xff;return (u8)((regs_[3]&regs_[1])|(ext&~regs_[1]));}
        case 8: pending_tcsr_=0; return regs_[8];
        case 9: if(!(pending_tcsr_&0x20))regs_[8]&=~0x20; return (u8)(timer_>>8);
        case 10:return (u8)timer_;
        case 11:return (u8)(output_compare_>>8);
        case 12:return (u8)output_compare_;
        case 13:if(!(pending_tcsr_&0x80))regs_[8]&=~0x80; return (u8)(input_capture_>>8);
        case 14:return (u8)input_capture_;
        default:return regs_[q];
    }
}
void HD63701::internalWrite(u8 q,u8 v){
    if(q>=0x80){iram_[q-0x80]=v;return;}
    if(q>=0x20)return;
    switch(q){
        case 0:
            regs_[0]=v;
            // Port 1 pins configured as inputs float high on this board.  The
            // callback represents the externally visible pin levels, not just
            // the output latch, so preserve the DDR mask here.
            if(bus_)bus_->write63701Port1((u8)((regs_[2]&regs_[0])|((u8)~regs_[0])));
            break;
        case 1:
            regs_[1]=v;
            if(bus_&&port2_written_){
                const u8 ddr=(u8)(regs_[1]&0x1f);
                if(ddr){
                    u8 data=regs_[3];
                    if(ddr!=0x1f)data=(u8)((regs_[3]&ddr)|((u8)~ddr));
                    bus_->write63701Port2((u8)(data&0x1f));
                }
            }
            break;
        case 2:
            regs_[2]=v;
            if(bus_)bus_->write63701Port1((u8)((regs_[2]&regs_[0])|((u8)~regs_[0])));
            break;
        case 3:
            regs_[3]=v;
            port2_written_=true;
            if(bus_){
                const u8 ddr=(u8)(regs_[1]&0x1f);
                if(ddr){
                    u8 data=regs_[3];
                    if(ddr!=0x1f)data=(u8)((regs_[3]&ddr)|((u8)~ddr));
                    bus_->write63701Port2((u8)(data&0x1f));
                }
            }
            break;
        case 8:
            // Status bits 7..5 are read-only flags.  A TCSR write updates only
            // control bits and preserves pending status exactly like the 6801/63701.
            regs_[8]=(u8)((regs_[8]&0xe0)|(v&0x1f));
            pending_tcsr_&=regs_[8];
            break;
        case 9:
            // On HD6301/63701, writing counter high latches the byte and also
            // forces the live free-running counter to FFF8 until CL is written.
            regs_[9]=v; timer_=0xfff8;
            break;
        case 10: timer_=(u16)(((u16)regs_[9]<<8)|v); regs_[10]=v; break;
        case 11:
            // OCF is cleared by writing either OCR byte only after TCSR was
            // read with no later OCF event pending.  Reading OCR never clears it.
            if(!(pending_tcsr_&0x40))regs_[8]&=~0x40;
            regs_[11]=v;
            output_compare_=(u16)(((u16)v<<8)|(output_compare_&0x00ff));
            break;
        case 12:
            if(!(pending_tcsr_&0x40))regs_[8]&=~0x40;
            regs_[12]=v;
            output_compare_=(u16)((output_compare_&0xff00)|v);
            break;
        default: regs_[q]=v; break;
    }
}
u8 HD63701::rd(u16 a){if(a<0x100)return internalRead((u8)a);return bus_?bus_->read63701(a):0xff;}void HD63701::wr(u16 a,u8 v){if(a<0x100)internalWrite((u8)a,v);else if(bus_)bus_->write63701(a,v);}u16 HD63701::rd16(u16 a){return (u16)((rd(a)<<8)|rd((u16)(a+1)));}u8 HD63701::f8(){return rd(pc_++);}u16 HD63701::f16(){u16 h=f8();return (u16)((h<<8)|f8());}
void HD63701::push8(u8 v){wr(sp_,v);sp_--;}void HD63701::push16(u16 v){push8((u8)v);push8((u8)(v>>8));}u8 HD63701::pull8(){return rd(++sp_);}u16 HD63701::pull16(){u16 h=pull8();return (u16)((h<<8)|pull8());}
void HD63701::setNZ8(u8 v){cc_&=~(N|Z);if(v&0x80)cc_|=N;if(!v)cc_|=Z;}void HD63701::setNZ16(u16 v){cc_&=~(N|Z);if(v&0x8000)cc_|=N;if(!v)cc_|=Z;}
u8 HD63701::sub8(u8 a,u8 b,unsigned br){unsigned bb=(unsigned)b+br;u8 q=(u8)((unsigned)a-bb);cc_&=~(N|Z|V|C);setNZ8(q);if((unsigned)a<bb)cc_|=C;if(((a^b)&(a^q)&0x80)!=0)cc_|=V;return q;}u16 HD63701::sub16(u16 a,u16 b){u16 q=(u16)(a-b);cc_&=~(N|Z|V|C);setNZ16(q);if(a<b)cc_|=C;if(((a^b)&(a^q)&0x8000)!=0)cc_|=V;return q;}
u8 HD63701::add8(u8 a,u8 b,unsigned ci){unsigned r=(unsigned)a+b+ci;u8 q=(u8)r;cc_&=~(H|N|Z|V|C);setNZ8(q);if(((a&15)+(b&15)+ci)&16)cc_|=H;if(r&0x100)cc_|=C;if((~(a^b)&(a^q)&0x80)!=0)cc_|=V;return q;}u16 HD63701::add16(u16 a,u16 b){u32 r=(u32)a+b;u16 q=(u16)r;cc_&=~(N|Z|V|C);setNZ16(q);if(r&0x10000)cc_|=C;if((~(a^b)&(a^q)&0x8000)!=0)cc_|=V;return q;}
u8 HD63701::logic8(u8 v){cc_&=~(N|Z|V);setNZ8(v);return v;}u16 HD63701::logic16(u16 v){cc_&=~(N|Z|V);setNZ16(v);return v;}
u8 HD63701::neg8(u8 v){u8 q=(u8)(0-v);cc_&=~(N|Z|V|C);setNZ8(q);if(v==0x80)cc_|=V;if(v)cc_|=C;return q;}u8 HD63701::com8(u8 v){u8 q=(u8)~v;cc_&=~(N|Z|V);setNZ8(q);cc_|=C;return q;}u8 HD63701::lsr8(u8 v){u8 c=v&1,q=v>>1;cc_&=~(N|Z|V|C);if(!q)cc_|=Z;if(c)cc_|=C|V;return q;}u8 HD63701::ror8(u8 v){u8 q=(v>>1)|((cc_&C)?0x80:0),c=v&1;cc_&=~(N|Z|V|C);setNZ8(q);if(c)cc_|=C;if(((cc_&N)!=0)!=((cc_&C)!=0))cc_|=V;return q;}u8 HD63701::asr8(u8 v){u8 q=(v>>1)|(v&0x80),c=v&1;cc_&=~(N|Z|V|C);setNZ8(q);if(c)cc_|=C;if(((cc_&N)!=0)!=((cc_&C)!=0))cc_|=V;return q;}u8 HD63701::asl8(u8 v){u16 r=(u16)v<<1;u8 q=r;cc_&=~(N|Z|V|C);setNZ8(q);if(r&0x100)cc_|=C;if(((cc_&N)!=0)!=((cc_&C)!=0))cc_|=V;return q;}u8 HD63701::rol8(u8 v){u16 r=((u16)v<<1)|((cc_&C)?1:0);u8 q=r;cc_&=~(N|Z|V|C);setNZ8(q);if(r&0x100)cc_|=C;if(((cc_&N)!=0)!=((cc_&C)!=0))cc_|=V;return q;}u8 HD63701::dec8(u8 v){u8 q=v-1;cc_&=~(N|Z|V);setNZ8(q);if(v==0x80)cc_|=V;return q;}u8 HD63701::inc8(u8 v){u8 q=v+1;cc_&=~(N|Z|V);setNZ8(q);if(v==0x7f)cc_|=V;return q;}void HD63701::tst8(u8 v){cc_&=~(N|Z|V|C);setNZ8(v);}u8 HD63701::clr8(){cc_&=~(N|V|C);cc_|=Z;return 0;}
bool HD63701::branchCond(unsigned c)const{bool n=cc_&N,z=cc_&Z,v=cc_&V,cy=cc_&C;switch(c){case 0:return true;case 1:return false;case 2:return !cy&&!z;case 3:return cy||z;case 4:return !cy;case 5:return cy;case 6:return !z;case 7:return z;case 8:return !v;case 9:return v;case 10:return !n;case 11:return n;case 12:return n==v;case 13:return n!=v;case 14:return !z&&(n==v);default:return z||(n!=v);}}
u16 HD63701::ea(int mode){if(mode==1)return f8();if(mode==2)return (u16)(x_+f8());if(mode==3)return f16();return 0;}u8 HD63701::rv(int mode,u16& a){if(mode==0)return f8();a=ea(mode);return rd(a);}u16 HD63701::rw(int mode,u16& a){if(mode==0)return f16();a=ea(mode);return rd16(a);}
int HD63701::groupA(u8 op,int mode){
    u16 ad=0,w;u8 v;switch(op&15){
        case 0:v=rv(mode,ad);a_=sub8(a_,v);break;
        case 1:v=rv(mode,ad);sub8(a_,v);break;
        case 2:v=rv(mode,ad);a_=sub8(a_,v,(cc_&C)?1:0);break;
        case 3:w=rw(mode,ad);{u16 d=(u16)((a_<<8)|b_);d=sub16(d,w);a_=d>>8;b_=d;}break;
        case 4:v=rv(mode,ad);a_=logic8(a_&v);break;
        case 5:v=rv(mode,ad);logic8(a_&v);break;
        case 6:v=rv(mode,ad);a_=logic8(v);break;
        case 7:
            if(mode==0){ad=pc_++;logic8(a_);wr(ad,a_);}else{ad=ea(mode);logic8(a_);wr(ad,a_);}break;
        case 8:v=rv(mode,ad);a_=logic8(a_^v);break;
        case 9:v=rv(mode,ad);a_=add8(a_,v,(cc_&C)?1:0);break;
        case 10:v=rv(mode,ad);a_=logic8(a_|v);break;
        case 11:v=rv(mode,ad);a_=add8(a_,v);break;
        case 12:w=rw(mode,ad);sub16(x_,w);break;
        case 13:
            if(mode==0){const s8 d=(s8)f8();push16(pc_);pc_=(u16)(pc_+d);}else{ad=ea(mode);push16(pc_);pc_=ad;}break;
        case 14:w=rw(mode,ad);sp_=logic16(w);break;
        case 15:
            if(mode==0){ad=pc_;pc_=(u16)(pc_+2);logic16(sp_);wr(ad,(u8)(sp_>>8));wr((u16)(ad+1),(u8)sp_);}else{ad=ea(mode);logic16(sp_);wr(ad,(u8)(sp_>>8));wr((u16)(ad+1),(u8)sp_);}break;
    }
    return 0;
}
int HD63701::groupB(u8 op,int mode){
    u16 ad=0,w;u8 v;switch(op&15){
        case 0:v=rv(mode,ad);b_=sub8(b_,v);break;
        case 1:v=rv(mode,ad);sub8(b_,v);break;
        case 2:v=rv(mode,ad);b_=sub8(b_,v,(cc_&C)?1:0);break;
        case 3:w=rw(mode,ad);{u16 d=(u16)((a_<<8)|b_);d=add16(d,w);a_=d>>8;b_=d;}break;
        case 4:v=rv(mode,ad);b_=logic8(b_&v);break;
        case 5:v=rv(mode,ad);logic8(b_&v);break;
        case 6:v=rv(mode,ad);b_=logic8(v);break;
        case 7:
            if(mode==0){ad=pc_++;logic8(b_);wr(ad,b_);}else{ad=ea(mode);logic8(b_);wr(ad,b_);}break;
        case 8:v=rv(mode,ad);b_=logic8(b_^v);break;
        case 9:v=rv(mode,ad);b_=add8(b_,v,(cc_&C)?1:0);break;
        case 10:v=rv(mode,ad);b_=logic8(b_|v);break;
        case 11:v=rv(mode,ad);b_=add8(b_,v);break;
        case 12:w=rw(mode,ad);{u16 d=logic16(w);a_=d>>8;b_=d;}break;
        case 13:
            if(mode==0){ad=pc_;pc_=(u16)(pc_+2);const u16 d=(u16)((a_<<8)|b_);logic16(d);wr(ad,a_);wr((u16)(ad+1),b_);}else{ad=ea(mode);const u16 d=(u16)((a_<<8)|b_);logic16(d);wr(ad,a_);wr((u16)(ad+1),b_);}break;
        case 14:w=rw(mode,ad);x_=logic16(w);break;
        case 15:
            if(mode==0){ad=pc_;pc_=(u16)(pc_+2);logic16(x_);wr(ad,(u8)(x_>>8));wr((u16)(ad+1),(u8)x_);}else{ad=ea(mode);logic16(x_);wr(ad,(u8)(x_>>8));wr((u16)(ad+1),(u8)x_);}break;
    }
    return 0;
}

void HD63701::takeIRQ(u16 vec){if(wai_)wai_=false;else{push16(pc_);push16(x_);push8(a_);push8(b_);push8(cc_);}cc_|=I;pc_=rd16(vec);}
void HD63701::advanceTimer(int c){const u16 old=timer_;timer_=(u16)(timer_+c);if(timer_<old){regs_[8]|=0x20;pending_tcsr_|=0x20;}if((old<output_compare_&&timer_>=output_compare_)||(timer_<old&&(output_compare_>=old||output_compare_<=timer_))){regs_[8]|=0x40;pending_tcsr_|=0x40;}}
int HD63701::step(){
    // HD63701V0 instruction timings from the 63701 timing table.  A value of
    // four is used for the hardware's trap/undocumented entries, matching the
    // established device model's non-zero illegal-opcode timing.
    static const u8 kCycles[256]={
        4,1,4,4,1,1,1,1,1,1,1,1,1,1,1,1,
        1,1,4,4,4,4,1,1,2,2,4,1,4,4,4,4,
        3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,
        1,1,3,3,1,1,4,4,4,5,1,10,5,7,9,12,
        1,4,4,1,1,4,1,1,1,1,1,4,1,1,4,1,
        1,4,4,1,1,4,1,1,1,1,1,4,1,1,4,1,
        6,7,7,6,6,7,6,6,6,6,6,5,6,4,3,5,
        6,6,6,6,6,6,6,6,6,6,6,4,6,4,3,5,
        2,2,2,3,2,2,2,4,2,2,2,2,3,5,3,4,
        3,3,3,4,3,3,3,3,3,3,3,3,4,5,4,4,
        4,4,4,5,4,4,4,4,4,4,4,4,5,5,5,5,
        4,4,4,5,4,4,4,4,4,4,4,4,5,6,5,5,
        2,2,2,3,2,2,2,4,2,2,2,2,3,4,3,4,
        3,3,3,4,3,3,3,3,3,3,3,3,4,4,4,4,
        4,4,4,5,4,4,4,4,4,4,4,4,5,5,5,5,
        4,4,4,5,4,4,4,4,4,4,4,4,5,5,5,5
    };
    if(reset_line_)return 1;
    const bool deferIrq=irq_delay_!=0;
    if(irq_delay_)--irq_delay_;
    // SLP is released by an external interrupt request even if I masks entry.
    if(irq_&&slp_)slp_=false;
    if(!deferIrq&&irq_&&!(cc_&I)){takeIRQ(0xfff8);advanceTimer(12);return 12;}
    if(!deferIrq&&(regs_[8]&0x40)&&(regs_[8]&0x08)&&!(cc_&I)){takeIRQ(0xfff4);advanceTimer(12);return 12;}
    if(!deferIrq&&(regs_[8]&0x20)&&(regs_[8]&0x04)&&!(cc_&I)){takeIRQ(0xfff2);advanceTimer(12);return 12;}
    if(wai_||slp_){advanceTimer(1);return 1;}

    const u8 op=f8(); int c=kCycles[op];
    auto trap=[&](){++trap_count_;takeIRQ(0xffee);};

    if(op==0x00||op==0x02||op==0x03||op==0x14||op==0x15||(op>=0x1c&&op<=0x1f) ||
       op==0x41||op==0x42||op==0x45||op==0x4b||op==0x4e||op==0x51||op==0x52||op==0x55||op==0x5b||op==0x5e){
        trap();
    } else if(op==0x01){}
    else if(op==0x04){u16 d=(u16)((a_<<8)|b_);cc_&=~(N|Z|V|C);if(d&1)cc_|=C;d>>=1;if(!d)cc_|=Z;if(((cc_&N)!=0)!=((cc_&C)!=0))cc_|=V;a_=d>>8;b_=d;}
    else if(op==0x05){u16 d=(u16)((a_<<8)|b_);u32 r=(u32)d<<1;d=(u16)r;cc_&=~(N|Z|V|C);setNZ16(d);if(r&0x10000)cc_|=C;if(((cc_&N)!=0)!=((cc_&C)!=0))cc_|=V;a_=d>>8;b_=d;}
    else if(op==0x06){cc_=a_;irq_delay_=1;}
    else if(op==0x07){a_=cc_;}
    else if(op==0x08){x_++;cc_&=~Z;if(!x_)cc_|=Z;}
    else if(op==0x09){x_--;cc_&=~Z;if(!x_)cc_|=Z;}
    else if(op==0x0a){cc_&=~V;}else if(op==0x0b){cc_|=V;}else if(op==0x0c){cc_&=~C;}else if(op==0x0d){cc_|=C;}else if(op==0x0e){cc_&=~I;irq_delay_=1;}else if(op==0x0f){cc_|=I;irq_delay_=1;}
    else if(op==0x10){a_=sub8(a_,b_);}else if(op==0x11){sub8(a_,b_);}else if(op==0x12||op==0x13){x_=(u16)(x_+rd((u16)(sp_+1)));}
    else if(op==0x16){b_=logic8(a_);}else if(op==0x17){a_=logic8(b_);}else if(op==0x18){u16 d=(u16)((a_<<8)|b_),t=x_;x_=d;a_=t>>8;b_=t;}
    else if(op==0x19){unsigned cf=0,lo=a_&15,msn=a_&0xf0;if(lo>9||(cc_&H))cf|=6;if(msn>0x80&&lo>9)cf|=0x60;if(msn>0x90||(cc_&C))cf|=0x60;u16 r=(u16)(a_+cf);cc_&=~(N|Z|V);if(r&0x100)cc_|=C;a_=(u8)r;setNZ8(a_);}
    else if(op==0x1a){slp_=true;}else if(op==0x1b){a_=add8(a_,b_);}
    else if(op>=0x20&&op<=0x2f){const s8 d=(s8)f8();if(branchCond(op&15))pc_=(u16)(pc_+d);}
    else if(op==0x30){x_=(u16)(sp_+1);}else if(op==0x31){sp_++;}else if(op==0x32){a_=pull8();}else if(op==0x33){b_=pull8();}else if(op==0x34){sp_--;}else if(op==0x35){sp_=(u16)(x_-1);}else if(op==0x36){push8(a_);}else if(op==0x37){push8(b_);}else if(op==0x38){x_=pull16();}else if(op==0x39){pc_=pull16();}else if(op==0x3a){x_=(u16)(x_+b_);}else if(op==0x3b){cc_=pull8();b_=pull8();a_=pull8();x_=pull16();pc_=pull16();}else if(op==0x3c){push16(x_);}else if(op==0x3d){u16 d=(u16)a_*b_;a_=d>>8;b_=(u8)d;cc_&=~(Z|C);if(!d)cc_|=Z;if(d&0x80)cc_|=C;}else if(op==0x3e){push16(pc_);push16(x_);push8(a_);push8(b_);push8(cc_);cc_|=I;wai_=true;}else if(op==0x3f){push16(pc_);push16(x_);push8(a_);push8(b_);push8(cc_);cc_|=I;pc_=rd16(0xfffa);}
    else if(op>=0x40&&op<=0x5f){u8& r=op<0x50?a_:b_;switch(op&15){case 0:r=neg8(r);break;case 3:r=com8(r);break;case 4:r=lsr8(r);break;case 6:r=ror8(r);break;case 7:r=asr8(r);break;case 8:r=asl8(r);break;case 9:r=rol8(r);break;case 10:r=dec8(r);break;case 12:r=inc8(r);break;case 13:tst8(r);break;case 15:r=clr8();break;default:break;}}
    else if(op==0x61||op==0x62||op==0x65||op==0x6b||op==0x71||op==0x72||op==0x75||op==0x7b){u8 mask=f8();u16 ad=(op<0x70)?(u16)(x_+f8()):f8();u8 v=rd(ad),q=v;switch(op&15){case 1:q=(u8)(v&mask);wr(ad,q);logic8(q);break;case 2:q=(u8)(v|mask);wr(ad,q);logic8(q);break;case 5:q=(u8)(v^mask);wr(ad,q);logic8(q);break;case 11:logic8((u8)(v&mask));break;}}
    else if(op>=0x60&&op<=0x6f){u16 ad=(u16)(x_+f8());u8 v=rd(ad);switch(op&15){case 0:v=neg8(v);wr(ad,v);break;case 3:v=com8(v);wr(ad,v);break;case 4:v=lsr8(v);wr(ad,v);break;case 6:v=ror8(v);wr(ad,v);break;case 7:v=asr8(v);wr(ad,v);break;case 8:v=asl8(v);wr(ad,v);break;case 9:v=rol8(v);wr(ad,v);break;case 10:v=dec8(v);wr(ad,v);break;case 12:v=inc8(v);wr(ad,v);break;case 13:tst8(v);break;case 14:pc_=ad;break;case 15:wr(ad,clr8());break;default:trap();break;}}
    else if(op>=0x70&&op<=0x7f){u16 ad=f16();u8 v=rd(ad);switch(op&15){case 0:v=neg8(v);wr(ad,v);break;case 3:v=com8(v);wr(ad,v);break;case 4:v=lsr8(v);wr(ad,v);break;case 6:v=ror8(v);wr(ad,v);break;case 7:v=asr8(v);wr(ad,v);break;case 8:v=asl8(v);wr(ad,v);break;case 9:v=rol8(v);wr(ad,v);break;case 10:v=dec8(v);wr(ad,v);break;case 12:v=inc8(v);wr(ad,v);break;case 13:tst8(v);break;case 14:pc_=ad;break;case 15:wr(ad,clr8());break;default:trap();break;}}
    else if(op>=0x80&&op<=0xbf)groupA(op,(op>>4)-8);
    else if(op>=0xc0)groupB(op,(op>>4)-12);

    advanceTimer(c);return c;
}
int HD63701::run(int cycles){int u=0;while(u<cycles)u+=step();return u;}
} // namespace board_pacland
