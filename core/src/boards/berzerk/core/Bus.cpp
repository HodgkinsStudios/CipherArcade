#include "Bus.h"
#include "../audio/BerzerkAudio.h"
#include "../input/BerzerkInput.h"
#include "../cpu/Z80.h"
#include <algorithm>

namespace board_berzerk {
Bus::Bus() : audio_(0), input_(0), cpu_(0), magic_control_(0), last_shift_data_(0),
    intercept_(1), irq_enabled_(false), nmi_enabled_(false), led_(false), v256_(true) {
    program_rom_.fill(0xff); nvram_.fill(0); video_ram_.fill(0); color_ram_.fill(0);
}
void Bus::connect(BerzerkAudio* a, BerzerkInput* i, Z80* c){ audio_=a; input_=i; cpu_=c; }
bool Bus::installProgramROM(const std::vector<u8>& r){ if(r.size()!=program_rom_.size()) return false; std::copy(r.begin(),r.end(),program_rom_.begin()); return true; }
void Bus::reset(bool cold){
    // The 0x0800-0x0bff RAM is battery-backed on the original ZPU board, so a
    // power/reset cycle must not erase it. The constructor supplies the
    // factory/first-run all-zero state; the frontend restores persisted NVRAM.
    if(cold){video_ram_.fill(0);color_ram_.fill(0);}
    magic_control_=0;last_shift_data_=0;intercept_=1;irq_enabled_=false;nmi_enabled_=false;led_=false;v256_=true;
}

u8 Bus::read8(u16 a){
    if(a<=0x07ff) return program_rom_[a];
    if(a>=0x0800 && a<=0x0fff) return nvram_[(a-0x0800)&0x03ff];
    if(a>=0x1000 && a<=0x3fff) return program_rom_[a];
    if(a>=0x4000 && a<=0x7fff) return video_ram_[(a-0x4000)&0x1fff];
    if(a>=0x8000 && a<=0xbfff) return color_ram_[(a-0x8000)&0x07ff];
    return 0xff;
}
void Bus::write8(u16 a,u8 v){
    if(a>=0x0800 && a<=0x0fff){nvram_[(a-0x0800)&0x03ff]=v;return;}
    if(a>=0x4000 && a<=0x5fff){video_ram_[a-0x4000]=v;return;}
    if(a>=0x6000 && a<=0x7fff){magicWrite(a-0x6000,v);return;}
    if(a>=0x8000 && a<=0xbfff){color_ram_[(a-0x8000)&0x07ff]=v;return;}
}

u8 Bus::reverse8(u8 v){ v=(u8)((v&0x55)<<1|(v&0xaa)>>1);v=(u8)((v&0x33)<<2|(v&0xcc)>>2);return (u8)((v<<4)|(v>>4)); }

// 74181 in logic mode (M=1, Cn=0), using the same gate equations as the TTL.
u8 Bus::alu74181(u8 a,u8 b,u8 s){
    int av[4],bv[4],sv[4],ap[4],bp[4],fp[4];
    for(int n=0;n<4;++n){av[n]=(a>>n)&1;bv[n]=(b>>n)&1;sv[n]=(s>>n)&1;}
    for(int n=0;n<4;++n){
        ap[n]=!(av[n] | (bv[n]&sv[0]) | (sv[1]&(!bv[n])));
        bp[n]=!(((!bv[n])&sv[2]&av[n]) | (av[n]&bv[n]&sv[3]));
        // M=1 makes MP=0, so each F stage becomes !0 XOR (!AP & BP).
        fp[n]=1 ^ ((!ap[n]) & bp[n]);
    }
    return (u8)(fp[0]|(fp[1]<<1)|(fp[2]<<2)|(fp[3]<<3));
}
void Bus::magicWrite(u16 off,u8 data){
    const u8 cur=video_ram_[off&0x1fff];
    u8 shifted=(u8)((((u16)last_shift_data_<<8)|data)>>(magic_control_&7));
    if(magic_control_&8) shifted=reverse8(shifted);
    if(shifted&cur) intercept_=0;
    const u8 sel=(magic_control_>>4)&0x0f;
    const u8 alu=(u8)((alu74181(shifted>>4,cur>>4,sel)<<4)|alu74181(shifted&15,cur&15,sel));
    video_ram_[off&0x1fff]=(u8)(alu^0xff);
    last_shift_data_=data&0x7f;
}
void Bus::magicControl(u8 d){magic_control_=d;last_shift_data_=0;intercept_=1;}
u8 Bus::interceptV256() const {return (u8)(((intercept_^1)<<7)|(v256_?1:0));}

u8 Bus::ioRead(u16 port){
    const u8 p=(u8)port;
    if(p>=0x40&&p<=0x47) return audio_?audio_->readRegister(p-0x40):0;
    switch(p){
        case 0x48:return input_?input_->readP1():0xff;
        case 0x49:return input_?input_->readSystem():0xff;
        case 0x4a:return input_?input_->readP2():0xff;
        case 0x4c:nmi_enabled_=true;return 0;
        case 0x4d:nmi_enabled_=false;return 0;
        case 0x4e:if(cpu_)cpu_->clearIrq();return interceptV256();
        default:break;
    }
    if(p>=0x60&&p<=0x7f){
        switch(0x60|(p&7)){
            case 0x60:return input_?input_->readF3():0xff;
            case 0x61:return input_?input_->readF2():0xff;
            case 0x62:return input_?input_->readF6():0xff;
            case 0x63:return input_?input_->readF5():0xff;
            case 0x64:return input_?input_->readF4():0xff;
            case 0x65:return input_?input_->readSW2():0xff;
            case 0x66:led_=false;return 0;
            case 0x67:led_=true;return 0;
        }
    }
    return 0xff;
}
void Bus::ioWrite(u16 port,u8 v){
    const u8 p=(u8)port;
    if(p>=0x40&&p<=0x47){if(audio_)audio_->writeRegister(p-0x40,v);return;}
    switch(p){
        case 0x4b:magicControl(v);return;
        case 0x4c:nmi_enabled_=true;return;
        case 0x4d:nmi_enabled_=false;return;
        case 0x4f:irq_enabled_=(v&1)!=0;return;
        default:break;
    }
    if(p>=0x60&&p<=0x7f){u8 b=0x60|(p&7);if(b==0x66)led_=false;else if(b==0x67)led_=true;}
}
u8 Bus::interruptAcknowledge(u8){ if(cpu_) cpu_->clearIrq(); return 0xfc; }
} // namespace board_berzerk
