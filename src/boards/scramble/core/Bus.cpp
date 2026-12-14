#include "Bus.h"
#include "../input/ScrambleInput.h"
#include "../audio/ScrambleAudio.h"
#include "../cpu/Z80.h"

namespace board_scramble {

MainBus::Ppi8255::Ppi8255():control(0x9b),inte1(false),inte2(false){
    for(int i=0;i<3;++i){output[i]=input[i]=0;}
    for(int i=0;i<2;++i){ibf[i]=false;obf[i]=true;inte[i]=intr[i]=false;}
}

MainBus::MainBus():input_(0),audio_(0),soundCpu_(0){rom_.fill(0xff);reset(true);}
void MainBus::connect(ScrambleInput* i,ScrambleAudio* a,Z80* s){input_=i;audio_=a;soundCpu_=s;}

int MainBus::groupMode(const Ppi8255& p,int group){
    if(group==0){const int m=(p.control>>5)&3;return m==0?0:(m==1?1:2);}
    return (p.control&0x04)?1:0;
}
bool MainBus::portInput(const Ppi8255& p,int port){return port==0?(p.control&0x10)!=0:(p.control&0x02)!=0;}

void MainBus::checkInterrupt(Ppi8255& p,int port){
    if(port==0){
        const int mode=groupMode(p,0);
        if(mode==1) p.intr[0]=p.inte[0]&&(portInput(p,0)?p.ibf[0]:p.obf[0]);
        else if(mode==2) p.intr[0]=(p.inte1&&p.obf[0])||(p.inte2&&p.ibf[0]);
    }else if(groupMode(p,1)==1){
        p.intr[1]=p.inte[1]&&(portInput(p,1)?p.ibf[1]:p.obf[1]);
    }
}
void MainBus::setIbf(Ppi8255& p,int port,bool state){p.ibf[port]=state;checkInterrupt(p,port);}
void MainBus::setObf(Ppi8255& p,int port,bool state){p.obf[port]=state;checkInterrupt(p,port);}
void MainBus::setInte(Ppi8255& p,int port,bool state){p.inte[port]=state;checkInterrupt(p,port);}

u8 MainBus::externalRead(bool second,int port) const {
    if(second) return port==2?protectionResult_:0x00;
    if(!input_) return 0xff;
    if(port==0) return input_->readIN0();
    if(port==1) return input_->readIN1();
    return input_->readIN2((protectionResult_ & 0x80) != 0);
}
void MainBus::externalWrite(bool second,int port,u8 value){
    if(!second) return;
    if(port==0){soundLatch_=value;return;}
    if(port==1){
        if((lastSoundControl_&0x08) && !(value&0x08) && soundCpu_) soundCpu_->requestIrq(0xff);
        if(audio_) audio_->setEnabled((value&0x10)==0);
        lastSoundControl_=value;
        return;
    }
    if(port==2) protectionWrite(value);
}


void MainBus::protectionWrite(u8 data){
    // Scramble security PAL (6J), modeled as the nibble-sequential arithmetic
    // circuit exercised by the original program. This produces the documented
    // F0/B0/40/60 protection responses without keying behavior to program PCs.
    protectionState_=static_cast<u16>(((protectionState_<<4)|(data&0x0f))&0x0fff);
    const int num1=(protectionState_>>8)&0x0f;
    const int num2=(protectionState_>>4)&0x0f;
    const int op=protectionState_&0x0f;
    switch(op){
        case 0x6: protectionResult_^=0x80; break;
        case 0x9: protectionResult_=static_cast<u8>((num1<0x0f?num1+1:0x0f)<<4); break;
        case 0xb: protectionResult_=static_cast<u8>((num2>num1?num2-num1:0)<<4); break;
        case 0xa: protectionResult_=0; break;
        case 0xf: protectionResult_=static_cast<u8>((num1>num2?num1-num2:0)<<4); break;
        default: break;
    }
}

u8 MainBus::ppiOutputPcValue(const Ppi8255& p) const {
    // Match i8255_device::output_pc(). Bits configured as simple inputs are
    // electrically tri-stated; MAME's default tri-state callback reads high.
    u8 data=0,mask=0,bmask=0x0f;
    const int am=groupMode(p,0);
    if(am==0){
        if(pcUpperInput(p))data|=0xf0;else mask|=0xf0;
    }else if(am==1){
        data|=p.intr[0]?0x08:0;
        if(portInput(p,0)){data|=p.ibf[0]?0x20:0;mask|=0xc0;}
        else {data|=p.obf[0]?0x80:0;mask|=0x30;}
    }else{
        bmask=0x07;
        data|=p.intr[0]?0x08:0;
        data|=p.ibf[0]?0x20:0;
        data|=p.obf[0]?0x80:0;
    }

    const int bm=groupMode(p,1);
    if(bm==0){
        if(pcLowerInput(p))data|=bmask;else mask|=bmask;
    }else{
        data|=p.intr[1]?0x01:0;
        data|=(portInput(p,1)?p.ibf[1]:p.obf[1])?0x02:0;
    }
    return static_cast<u8>(data|(p.output[2]&mask));
}

void MainBus::ppiOutputPc(Ppi8255& p,bool second){
    externalWrite(second,2,ppiOutputPcValue(p));
}

void MainBus::ppiSetMode(Ppi8255& p,bool second,u8 data){
    p.control=data;
    p.output[0]=0;p.input[0]=0;p.ibf[0]=false;p.obf[0]=true;p.inte[0]=false;p.inte1=false;p.inte2=false;p.intr[0]=false;
    externalWrite(second,0,portInput(p,0)?0xff:0x00);
    p.output[1]=0;p.input[1]=0;p.ibf[1]=false;p.obf[1]=true;p.inte[1]=false;p.intr[1]=false;
    externalWrite(second,1,portInput(p,1)?0xff:0x00);
    p.output[2]=0;p.input[2]=0;
    ppiOutputPc(p,second);
}
void MainBus::ppiSetPcBit(Ppi8255& p,bool second,int bit,bool state){
    const u8 mask=static_cast<u8>(1u<<bit);
    if(state)p.output[2]|=mask;else p.output[2]&=static_cast<u8>(~mask);
    const int am=groupMode(p,0), bm=groupMode(p,1);
    if(am==1){
        if(portInput(p,0)){
            if(bit==3)p.intr[0]=state;
            else if(bit==4)setInte(p,0,state);
            else if(bit==5)setIbf(p,0,state);
        }else{
            if(bit==3)p.intr[0]=state;
            else if(bit==6)setInte(p,0,state);
            else if(bit==7)setObf(p,0,state);
        }
    }else if(am==2){
        if(bit==3)p.intr[0]=state;
        else if(bit==4){p.inte2=state;checkInterrupt(p,0);}
        else if(bit==5)setIbf(p,0,state);
        else if(bit==6){p.inte1=state;checkInterrupt(p,0);}
        else if(bit==7)setObf(p,0,state);
    }
    if(bm==1){
        if(bit==0)p.intr[1]=state;
        else if(bit==1){if(portInput(p,1))setIbf(p,1,state);else setObf(p,1,state);}
        else if(bit==2)setInte(p,1,state);
    }
    ppiOutputPc(p,second);
}

u8 MainBus::ppiReadPc(Ppi8255& p,bool second){
    u8 data=0,mask=0,bmask=0x0f;
    const int am=groupMode(p,0);
    if(am==0){
        if(pcUpperInput(p)) mask|=0xf0; else data|=p.output[2]&0xf0;
    }else if(am==1){
        data|=p.intr[0]?0x08:0;
        if(portInput(p,0)){
            data|=p.ibf[0]?0x20:0; data|=p.inte[0]?0x10:0; mask|=0xc0;
        }else{
            data|=p.obf[0]?0x80:0; data|=p.inte[0]?0x40:0; mask|=0x30;
        }
        if(!pcUpperInput(p)){data|=p.output[2]&mask;mask=0;}
    }else{
        bmask=0x07;
        data|=p.intr[0]?0x08:0; data|=p.inte2?0x10:0; data|=p.ibf[0]?0x20:0;
        data|=p.inte1?0x40:0; data|=p.obf[0]?0x80:0;
    }
    const int bm=groupMode(p,1);
    if(bm==0){
        if(pcLowerInput(p)) mask|=bmask; else data|=p.output[2]&bmask;
    }else{
        data|=p.inte[1]?0x04:0; data|=p.intr[1]?0x01:0;
        data|=(portInput(p,1)?p.ibf[1]:p.obf[1])?0x02:0;
    }
    if(mask)data|=externalRead(second,2)&mask;
    return data;
}

u8 MainBus::ppiRead(Ppi8255& p,bool second,int port){
    port&=3;
    if(port==3)return p.control;
    if(port==2)return ppiReadPc(p,second);
    const int group=port==0?0:1, mode=groupMode(p,group);
    if(port==0 && mode==2){
        const u8 data=p.input[0];setIbf(p,0,false);p.intr[0]=false;p.input[0]=0;return data;
    }
    if(mode==0)return portInput(p,port)?externalRead(second,port):p.output[port];
    if(portInput(p,port)){
        const u8 data=p.input[port];setIbf(p,port,false);p.intr[port]=false;p.input[port]=0;return data;
    }
    return p.output[port];
}

void MainBus::ppiWrite(Ppi8255& p,bool second,int port,u8 data){
    port&=3;
    if(port==3){
        if(data&0x80) ppiSetMode(p,second,data);
        else { const int bit=(data>>1)&7; ppiSetPcBit(p,second,bit,(data&1)!=0); }
        return;
    }
    if(port==2){p.output[2]=data;ppiOutputPc(p,second);return;}
    const int group=port==0?0:1,mode=groupMode(p,group);
    if(port==0 && mode==2){p.output[0]=data;externalWrite(second,0,data);setObf(p,0,false);p.intr[0]=false;return;}
    if(portInput(p,port))return;
    p.output[port]=data;externalWrite(second,port,data);
    if(mode==1){setObf(p,port,false);p.intr[port]=false;}
}

void MainBus::reset(bool clearRam){
    if(clearRam){ram_.fill(0);video_.fill(0);attr_.fill(0);sprites_.fill(0);bullets_.fill(0);misc_.fill(0);}
    nmiEnable_=flipX_=flipY_=starsEnable_=backgroundEnable_=false;watchdogKicked_=false;
    soundLatch_=0;lastSoundControl_=0;protectionState_=0;protectionResult_=0;
    ppi0_=Ppi8255();ppi1_=Ppi8255();
    // MAME's i8255 reset calls set_mode(0x9b), including tri-state callbacks.
    ppiSetMode(ppi0_,false,0x9b);ppiSetMode(ppi1_,true,0x9b);
}

u8 MainBus::read8(u16 a){
    if(a<0x4000)return rom_[a];
    if(a>=0x4000&&a<0x4800)return ram_[a-0x4000];
    if(a>=0x4800&&a<0x5000)return video_[(a-0x4800)&0x03ff];
    if(a>=0x5000&&a<0x5800){
        const u16 o=(a-0x5000)&0x00ff;
        if(o<0x40)return attr_[o];
        if(o<0x60)return sprites_[o-0x40];
        if(o<0x80)return bullets_[o-0x60];
        return misc_[o-0x80];
    }
    // Schematic-derived watchdog decode: 0x7000 mirrored through 0x77ff.
    // A read resets the watchdog; the returned bus value is unmapped/high.
    if(a>=0x7000&&a<0x7800){watchdogKicked_=true;return 0xff;}
    // The End/Scramble PPI decode is deliberately very broad. Address bits
    // A8/A9 select either or both PPIs and A0/A1 select the PPI register.
    if(a>=0x8000){
        const u16 off=static_cast<u16>(a-0x8000);
        u8 result=0xff;
        if(off&0x0100) result=static_cast<u8>(result&ppiRead(ppi0_,false,off&3));
        if(off&0x0200) result=static_cast<u8>(result&ppiRead(ppi1_,true,off&3));
        return result;
    }
    return 0xff;
}
void MainBus::write8(u16 a,u8 v){
    if(a>=0x4000&&a<0x4800){ram_[a-0x4000]=v;return;}
    if(a>=0x4800&&a<0x5000){video_[(a-0x4800)&0x03ff]=v;return;}
    if(a>=0x5000&&a<0x5800){
        const u16 o=(a-0x5000)&0x00ff;
        if(o<0x40)attr_[o]=v;
        else if(o<0x60)sprites_[o-0x40]=v;
        else if(o<0x80)bullets_[o-0x60]=v;
        else misc_[o-0x80]=v;
        return;
    }
    // Outputs at 0x6801-0x6807 mirror with mask 0x07f8.
    if(a>=0x6800&&a<0x7000){
        switch(a&7){
            case 1:nmiEnable_=(v&1)!=0;break;
            case 2:break; // coin counter bookkeeping only
            case 3:backgroundEnable_=(v&1)!=0;break;
            case 4:starsEnable_=(v&1)!=0;break;
            case 5:break; // POUT2, unconnected by parent Scramble
            case 6:flipX_=(v&1)!=0;break;
            case 7:flipY_=(v&1)!=0;break;
            default:break;
        }
        return;
    }
    if(a>=0x8000){
        const u16 off=static_cast<u16>(a-0x8000);
        if(off&0x0100) ppiWrite(ppi0_,false,off&3,v);
        if(off&0x0200) ppiWrite(ppi1_,true,off&3,v);
    }
}

SoundBus::SoundBus():audio_(0),cpu_(0),main_(0){rom_.fill(0xff);reset(true);}
void SoundBus::connect(ScrambleAudio* a,Z80* c,const MainBus* m){audio_=a;cpu_=c;main_=m;}
void SoundBus::reset(bool clearRam){if(clearRam)ram_.fill(0);}
u8 SoundBus::read8(u16 a){
    if(a<0x2000)return rom_[a];
    // 0x8000-0x83ff mirrored by 0x6c00. With the filter decode occupying
    // A12=1, RAM appears in every A12=0 4K page from 0x8000 upward.
    if(a>=0x8000 && (a&0x1000)==0)return ram_[a&0x03ff];
    return 0xff;
}
void SoundBus::write8(u16 a,u8 v){
    if(a<0x8000)return;
    if((a&0x1000)==0){ram_[a&0x03ff]=v;return;}
    // 0x9000-0x9fff mirrored by 0x6000; address bits, not the data byte,
    // directly control the twelve CD4066 filter switches.
    if(audio_)audio_->setFilterOffset(a&0x0fff);
}
u8 SoundBus::ioRead(u16 p){
    if(!audio_)return 0xff;
    const u8 q=static_cast<u8>(p), latch=main_?main_->soundLatch():0;
    const u64 cyc=cpu_?cpu_->totalCycles():0;
    u8 result=0xff;
    if(q&0x20)result=static_cast<u8>(result&audio_->readData(0,latch,cyc));
    if(q&0x80)result=static_cast<u8>(result&audio_->readData(1,latch,cyc));
    return result;
}
void SoundBus::ioWrite(u16 p,u8 v){
    if(!audio_)return;
    const u8 q=static_cast<u8>(p);
    if(q&0x10)audio_->selectRegister(0,v);else if(q&0x20)audio_->writeData(0,v);
    if(q&0x40)audio_->selectRegister(1,v);else if(q&0x80)audio_->writeData(1,v);
}
u8 SoundBus::interruptAcknowledge(u8){if(cpu_)cpu_->clearIrq();return 0xff;}
} // namespace board_scramble
