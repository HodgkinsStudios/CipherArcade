#include "Z80DMA.h"
#include "Bus.h"
#include <algorithm>
namespace board_mariobros {
Z80DMA::Z80DMA() { reset(); }
void Z80DMA::reset() {
    reg_.fill(0); follow_.fill(0); num_follow_=cur_follow_=0;
    status_=0x38; read_mask_=1; read_index_=0; enabled_=false;
    ready_level_=false; force_ready_=false; address_a_=address_b_=count_=byte_counter_=0;
    total_bytes_=0;
}
void Z80DMA::queue(int g,int s) { if (num_follow_ < 8) follow_[num_follow_++] = g*REG_STRIDE+s; }
bool Z80DMA::isReady() const { return force_ready_ || (ready_level_ == (((wr(5)>>3)&1)!=0)); }
void Z80DMA::setReady(bool level) { ready_level_=level; status_=(status_&0xfd) | (isReady()?0:2); }
void Z80DMA::load() {
    address_a_=static_cast<u16>(r(0,1) | (static_cast<u16>(r(0,2))<<8));
    address_b_=static_cast<u16>(r(4,1) | (static_cast<u16>(r(4,2))<<8));
    count_=static_cast<u16>(r(0,3) | (static_cast<u16>(r(0,4))<<8));
    byte_counter_=0; force_ready_=false; status_|=0x30;
}
void Z80DMA::finishBlock() {
    enabled_=false; status_=static_cast<u8>(0x09 | (isReady()?0:2));
    if ((wr(0)&3)==1) status_|=0x10;
    if (wr(5)&0x20) { load(); enabled_=true; }
}
void Z80DMA::setupReadIndex(int start) {
    if (!read_mask_) return;
    for (int i=0;i<8;++i) { int x=(start+i)&7; if (read_mask_&(1u<<x)) { read_index_=x; return; } }
}
u8 Z80DMA::readPort() {
    u8 v=0;
    switch(read_index_) {
        case 0: v=status_; break;
        case 1: v=static_cast<u8>(byte_counter_); break;
        case 2: v=static_cast<u8>(byte_counter_>>8); break;
        case 3: v=static_cast<u8>(address_a_); break;
        case 4: v=static_cast<u8>(address_a_>>8); break;
        case 5: v=static_cast<u8>(address_b_); break;
        case 6: v=static_cast<u8>(address_b_>>8); break;
        default: v=0; break;
    }
    if ((read_mask_ & (read_mask_-1)) != 0) setupReadIndex((read_index_+1)&7);
    return v;
}
void Z80DMA::writePort(u8 data) {
    if (num_follow_ != 0) {
        const int index=follow_[cur_follow_++]; reg_[index]=data;
        if (cur_follow_>=num_follow_) { num_follow_=0; cur_follow_=0; }
        if (index==4*REG_STRIDE+3) { // interrupt control may itself request follow bytes
            num_follow_=0; cur_follow_=0;
            if (data&0x08) queue(4,5);
            if (data&0x10) queue(4,4);
        }
        // Read-mask follow is stored in our private read_mask_ rather than register file.
        if (index==6*REG_STRIDE+1) { read_mask_=data; setupReadIndex(0); }
        return;
    }

    cur_follow_=0;
    if ((data & 0x87)==0x00) { // WR2
        wr(2)=data; if(data&0x40) queue(2,1);
    } else if ((data & 0x87)==0x04) { // WR1
        wr(1)=data; if(data&0x40) queue(1,1);
    } else if ((data & 0x80)==0) { // WR0
        wr(0)=data;
        if (data&0x08) queue(0,1);
        if (data&0x10) queue(0,2);
        if (data&0x20) queue(0,3);
        if (data&0x40) queue(0,4);
    } else if ((data & 0x83)==0x80) { // WR3
        wr(3)=data; if(data&0x08) queue(3,1); if(data&0x10) queue(3,2);
        if(data&0x40) enabled_=true;
    } else if ((data & 0x83)==0x81) { // WR4
        wr(4)=data; if(data&0x04) queue(4,1); if(data&0x08) queue(4,2); if(data&0x10) queue(4,3);
    } else if ((data & 0xc7)==0x82) { // WR5
        wr(5)=data;
    } else if ((data & 0x83)==0x83) { // WR6 commands
        wr(6)=data;
        switch(data) {
            case 0xbf: read_mask_=1; read_index_=0; break; // read status
            case 0xa3: force_ready_=false; status_|=0x08; break;
            case 0xa7: setupReadIndex(0); break;
            case 0xc3: enabled_=false; force_ready_=false; status_=0x38; break;
            case 0xcf: load(); break;
            case 0x83: enabled_=false; break;
            case 0x87: enabled_=true; break;
            case 0xbb: queue(6,1); break;
            case 0xd3: count_=static_cast<u16>(r(0,3)|(static_cast<u16>(r(0,4))<<8)); byte_counter_=0; status_|=0x30; break;
            case 0xc7: r(1,1)=0; break;
            case 0xcb: r(2,1)=0; break;
            case 0xb3: force_ready_=true; break;
            case 0x8b: status_|=0x30; break;
            case 0xab: wr(3)|=0x20; break;
            case 0xaf: wr(3)&=static_cast<u8>(~0x20); break;
            default: break;
        }
    }
}
bool Z80DMA::busRequest() const { return enabled_ && isReady(); }
int Z80DMA::stepByte(Bus& bus) {
    if (!busRequest()) return 0;
    const bool aSource=((wr(0)>>2)&1)!=0;
    const bool aMemory=((wr(1)>>3)&1)==0;
    const bool bMemory=((wr(2)>>3)&1)==0;
    const u8 mode=wr(0)&3;
    u8 value=0xff;
    if (aSource) value=aMemory?bus.dmaRead(address_a_):bus.ioRead(address_a_);
    else value=bMemory?bus.dmaRead(address_b_):bus.ioRead(address_b_);
    if (mode==1 || mode==3) {
        if (aSource) { if(bMemory) bus.dmaWrite(address_b_,value); else bus.ioWrite(address_b_,value); }
        else { if(aMemory) bus.dmaWrite(address_a_,value); else bus.ioWrite(address_a_,value); }
    }
    const bool aFixed=(((wr(1)>>4)&2)==2), bFixed=(((wr(2)>>4)&2)==2);
    if(!aFixed) address_a_=static_cast<u16>(address_a_ + ((wr(1)&0x10)?1:-1));
    if(!bFixed) address_b_=static_cast<u16>(address_b_ + ((wr(2)&0x10)?1:-1));
    const bool final=(count_!=0 && byte_counter_==count_);
    ++byte_counter_; ++total_bytes_;
    if(final) finishBlock();
    const int srcTiming=3 - ((aSource?r(1,1):r(2,1))&3);
    const int dstTiming=3 - ((aSource?r(2,1):r(1,1))&3);
    return std::max(2,srcTiming+dstTiming);
}
}
