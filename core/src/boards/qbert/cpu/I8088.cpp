// Created by Jacob Hodgkins

#include "I8088.h"
#include <cstring>
#include <limits>

namespace board_qbert {

I8088::I8088() : bus_(0) { reset(); }

void I8088::reset() {
    std::memset(r_,0,sizeof(r_)); std::memset(s_,0,sizeof(s_));
    s_[CS]=0xffff; ip_=0; flags_=0x0002; seg_override_=-1;
    halted_=false; nmi_pending_=false; rep_continuation_=false; current_rep_continuation_=false; instruction_start_ip_=0; total_cycles_=0; unsupported_count_=0; last_opcode_=0;
}

u8 I8088::rb(u32 a) { return bus_ ? bus_->cpuRead8(a & 0xfffff) : 0xff; }
u16 I8088::rw(u32 a) { u8 l=rb(a), h=rb((a+1)&0xfffff); return static_cast<u16>(l | (h<<8)); }
void I8088::wb(u32 a,u8 v) { if(bus_) bus_->cpuWrite8(a&0xfffff,v); }
void I8088::ww(u32 a,u16 v) { wb(a,static_cast<u8>(v)); wb((a+1)&0xfffff,static_cast<u8>(v>>8)); }
u8 I8088::fetch8(){ u8 v=rb(linear(s_[CS],ip_)); ++ip_; return v; }
u16 I8088::fetch16(){ u8 l=fetch8(),h=fetch8(); return static_cast<u16>(l|(h<<8)); }
void I8088::push(u16 v){ r_[4]=static_cast<u16>(r_[4]-2); ww(linear(s_[SS],r_[4]),v); }
u16 I8088::pop(){ u16 v=rw(linear(s_[SS],r_[4])); r_[4]=static_cast<u16>(r_[4]+2); return v; }

u8 I8088::get8(int i) const { if(i<4) return static_cast<u8>(r_[i]&0xff); return static_cast<u8>(r_[i-4]>>8); }
void I8088::set8(int i,u8 v){ if(i<4) r_[i]=static_cast<u16>((r_[i]&0xff00)|v); else {int j=i-4; r_[j]=static_cast<u16>((r_[j]&0x00ff)|(v<<8));} }

u16 I8088::defaultSegForRM(u8 mod,u8 rm) const {
    const bool bpBased = (rm==2 || rm==3 || (rm==6 && mod!=0));
    return s_[bpBased?SS:DS];
}

I8088::EA I8088::decodeEA(u8 m) {
    u8 mod=m>>6, rm=m&7; EA e; e.reg=(mod==3); e.rm=rm; e.address=0;
    if(e.reg) return e;
    u16 base=0;
    switch(rm){
        case 0: base=static_cast<u16>(r_[3]+r_[6]); break;
        case 1: base=static_cast<u16>(r_[3]+r_[7]); break;
        case 2: base=static_cast<u16>(r_[5]+r_[6]); break;
        case 3: base=static_cast<u16>(r_[5]+r_[7]); break;
        case 4: base=r_[6]; break; case 5: base=r_[7]; break;
        case 6: if(mod==0) base=fetch16(); else base=r_[5]; break;
        default: base=r_[3]; break;
    }
    if(mod==1) base=static_cast<u16>(base + static_cast<s8>(fetch8()));
    else if(mod==2) base=static_cast<u16>(base + fetch16());
    u16 seg=(seg_override_>=0)?s_[seg_override_]:defaultSegForRM(mod,rm);
    e.address=linear(seg,base); return e;
}
u8 I8088::readRM8(const EA&e){return e.reg?get8(e.rm):rb(e.address);} u16 I8088::readRM16(const EA&e){return e.reg?r_[e.rm]:rw(e.address);}
void I8088::writeRM8(const EA&e,u8 v){if(e.reg)set8(e.rm,v);else wb(e.address,v);} void I8088::writeRM16(const EA&e,u16 v){if(e.reg)r_[e.rm]=v;else ww(e.address,v);}

bool I8088::parity(u8 v) const { v^=v>>4; v&=0xf; return ((0x6996>>v)&1)==0; }
void I8088::setSZP8(u8 v){flags_=(flags_&~(SF|ZF|PF))|(v?0:ZF)|(v&0x80?SF:0)|(parity(v)?PF:0);} 
void I8088::setSZP16(u16 v){flags_=(flags_&~(SF|ZF|PF))|(v?0:ZF)|(v&0x8000?SF:0)|(parity(static_cast<u8>(v))?PF:0);} 
void I8088::logic8(u8 v){flags_&=~(CF|OF|AF);setSZP8(v);} void I8088::logic16(u16 v){flags_&=~(CF|OF|AF);setSZP16(v);} 

u8 I8088::add8(u8 a,u8 b,u8 c){u16 z=static_cast<u16>(a)+b+c;u8 r=static_cast<u8>(z);flags_&=~(CF|AF|OF);if(z>0xff)flags_|=CF;if(((a^b^r)&0x10)!=0)flags_|=AF;if((~(a^b)&(a^r)&0x80)!=0)flags_|=OF;setSZP8(r);return r;}
u16 I8088::add16(u16 a,u16 b,u16 c){u32 z=static_cast<u32>(a)+b+c;u16 r=static_cast<u16>(z);flags_&=~(CF|AF|OF);if(z>0xffff)flags_|=CF;if(((a^b^r)&0x10)!=0)flags_|=AF;if((~(a^b)&(a^r)&0x8000)!=0)flags_|=OF;setSZP16(r);return r;}
u8 I8088::sub8(u8 a,u8 b,u8 c){u16 bb=static_cast<u16>(b)+c;u8 r=static_cast<u8>(a-bb);flags_&=~(CF|AF|OF);if(static_cast<u16>(a)<bb)flags_|=CF;if(((a^b^r)&0x10)!=0)flags_|=AF;if(((a^b)&(a^r)&0x80)!=0)flags_|=OF;setSZP8(r);return r;}
u16 I8088::sub16(u16 a,u16 b,u16 c){u32 bb=static_cast<u32>(b)+c;u16 r=static_cast<u16>(a-bb);flags_&=~(CF|AF|OF);if(static_cast<u32>(a)<bb)flags_|=CF;if(((a^b^r)&0x10)!=0)flags_|=AF;if(((a^b)&(a^r)&0x8000)!=0)flags_|=OF;setSZP16(r);return r;}

bool I8088::cond(int n) const {bool c=flags_&CF,z=flags_&ZF,s=flags_&SF,o=flags_&OF,p=flags_&PF;switch(n&15){case 0:return o;case 1:return !o;case 2:return c;case 3:return !c;case 4:return z;case 5:return !z;case 6:return c||z;case 7:return !c&&!z;case 8:return s;case 9:return !s;case 10:return p;case 11:return !p;case 12:return s!=o;case 13:return s==o;case 14:return z||(s!=o);default:return !z&&(s==o);}}

void I8088::interrupt(u8 vec,bool clearIf){push(flags() & static_cast<u16>(~TF)); if(clearIf) flags_&=~IF; flags_&=~TF; push(s_[CS]); push(ip_); ip_=rw(static_cast<u32>(vec)*4); s_[CS]=rw(static_cast<u32>(vec)*4+2); halted_=false;}
void I8088::nmi(){ nmi_pending_=true; halted_=false; }

int I8088::shift8(u8 sub,u8&v,unsigned count){if(!count)return 0;count&=0x1f;if(!count)return 0;u8 old=v;for(unsigned i=0;i<count;++i){switch(sub){case 0:{bool ms=v&0x80;v=static_cast<u8>((v<<1)|(ms?1:0));flags_=(flags_&~CF)|(ms?CF:0);break;}case 1:{bool l=v&1;v=static_cast<u8>((v>>1)|(l?0x80:0));flags_=(flags_&~CF)|(l?CF:0);break;}case 2:{bool ms=v&0x80;bool c=flags_&CF;v=static_cast<u8>((v<<1)|(c?1:0));flags_=(flags_&~CF)|(ms?CF:0);break;}case 3:{bool l=v&1;bool c=flags_&CF;v=static_cast<u8>((v>>1)|(c?0x80:0));flags_=(flags_&~CF)|(l?CF:0);break;}case 4:case 6:{bool ms=v&0x80;v=static_cast<u8>(v<<1);flags_=(flags_&~CF)|(ms?CF:0);setSZP8(v);break;}case 5:{bool l=v&1;v>>=1;flags_=(flags_&~CF)|(l?CF:0);setSZP8(v);break;}case 7:{bool l=v&1;v=static_cast<u8>((v>>1)|(v&0x80));flags_=(flags_&~CF)|(l?CF:0);setSZP8(v);break;}}}if(count==1){if(sub==0)flags_=(flags_&~OF)|(((v>>7)^(flags_&CF?1:0))?OF:0);else if(sub==1)flags_=(flags_&~OF)|(((v>>7)^((v>>6)&1))?OF:0);else if(sub==4||sub==6)flags_=(flags_&~OF)|(((v>>7)^(flags_&CF?1:0))?OF:0);else if(sub==5)flags_=(flags_&~OF)|(old&0x80?OF:0);else if(sub==7)flags_&=~OF;}return 1;}
int I8088::shift16(u8 sub,u16&v,unsigned count){if(!count)return 0;count&=0x1f;if(!count)return 0;u16 old=v;for(unsigned i=0;i<count;++i){switch(sub){case 0:{bool ms=v&0x8000;v=static_cast<u16>((v<<1)|(ms?1:0));flags_=(flags_&~CF)|(ms?CF:0);break;}case 1:{bool l=v&1;v=static_cast<u16>((v>>1)|(l?0x8000:0));flags_=(flags_&~CF)|(l?CF:0);break;}case 2:{bool ms=v&0x8000;bool c=flags_&CF;v=static_cast<u16>((v<<1)|(c?1:0));flags_=(flags_&~CF)|(ms?CF:0);break;}case 3:{bool l=v&1;bool c=flags_&CF;v=static_cast<u16>((v>>1)|(c?0x8000:0));flags_=(flags_&~CF)|(l?CF:0);break;}case 4:case 6:{bool ms=v&0x8000;v=static_cast<u16>(v<<1);flags_=(flags_&~CF)|(ms?CF:0);setSZP16(v);break;}case 5:{bool l=v&1;v>>=1;flags_=(flags_&~CF)|(l?CF:0);setSZP16(v);break;}case 7:{bool l=v&1;v=static_cast<u16>((v>>1)|(v&0x8000));flags_=(flags_&~CF)|(l?CF:0);setSZP16(v);break;}}}if(count==1){if(sub==0)flags_=(flags_&~OF)|(((v>>15)^(flags_&CF?1:0))?OF:0);else if(sub==1)flags_=(flags_&~OF)|(((v>>15)^((v>>14)&1))?OF:0);else if(sub==4||sub==6)flags_=(flags_&~OF)|(((v>>15)^(flags_&CF?1:0))?OF:0);else if(sub==5)flags_=(flags_&~OF)|(old&0x8000?OF:0);else if(sub==7)flags_&=~OF;}return 1;}

void I8088::mul8(u8 v){u16 z=static_cast<u16>(get8(0))*v;r_[0]=z;flags_&=~(CF|OF);if(z&0xff00)flags_|=CF|OF;}
void I8088::mul16(u16 v){u32 z=static_cast<u32>(r_[0])*v;r_[0]=static_cast<u16>(z);r_[2]=static_cast<u16>(z>>16);flags_&=~(CF|OF);if(r_[2])flags_|=CF|OF;}
void I8088::imul8(u8 v){s16 z=static_cast<s16>(static_cast<s8>(get8(0)))*static_cast<s8>(v);r_[0]=static_cast<u16>(z);flags_&=~(CF|OF);if(z < -128 || z > 127)flags_|=CF|OF;}
void I8088::imul16(u16 v){s32 z=static_cast<s32>(static_cast<s16>(r_[0]))*static_cast<s16>(v);r_[0]=static_cast<u16>(z);r_[2]=static_cast<u16>(static_cast<u32>(z)>>16);flags_&=~(CF|OF);if(z < -32768 || z > 32767)flags_|=CF|OF;}
void I8088::div8(u8 v){if(!v){interrupt(0);return;}u16 n=r_[0],q=n/v,rem=n%v;if(q>255){interrupt(0);return;}set8(0,static_cast<u8>(q));set8(4,static_cast<u8>(rem));}
void I8088::div16(u16 v){if(!v){interrupt(0);return;}u32 n=(static_cast<u32>(r_[2])<<16)|r_[0],q=n/v,rem=n%v;if(q>65535){interrupt(0);return;}r_[0]=static_cast<u16>(q);r_[2]=static_cast<u16>(rem);}
void I8088::idiv8(u8 v){s8 d=static_cast<s8>(v);if(!d){interrupt(0);return;}s16 n=static_cast<s16>(r_[0]),q=n/d,rem=n%d;if(q<-128||q>127){interrupt(0);return;}set8(0,static_cast<u8>(static_cast<s8>(q)));set8(4,static_cast<u8>(static_cast<s8>(rem)));}
void I8088::idiv16(u16 v){s16 d=static_cast<s16>(v);if(!d){interrupt(0);return;}s32 n=(static_cast<s32>(static_cast<s16>(r_[2]))<<16)|r_[0];s32 q=n/d,rem=n%d;if(q<-32768||q>32767){interrupt(0);return;}r_[0]=static_cast<u16>(static_cast<s16>(q));r_[2]=static_cast<u16>(static_cast<s16>(rem));}

int I8088::execOpcode(u8 op,int rep) {
    // ALU r/m,reg and reg,r/m families.
    if(op<=0x3d && (op&0x07)<=5 && (op>>3)<=7){int alu=(op>>3)&7,w=op&1,d=(op>>1)&1;if((op&7)<=3){u8 m=fetch8();int reg=(m>>3)&7;EA e=decodeEA(m);if(!w){u8 a=d?get8(reg):readRM8(e),b=d?readRM8(e):get8(reg),z=a;switch(alu){case 0:z=add8(a,b);break;case 1:z=a|b;logic8(z);break;case 2:z=add8(a,b,flags_&CF?1:0);break;case 3:z=sub8(a,b,flags_&CF?1:0);break;case 4:z=a&b;logic8(z);break;case 5:z=sub8(a,b);break;case 6:z=a^b;logic8(z);break;case 7:sub8(a,b);break;}if(alu!=7){if(d)set8(reg,z);else writeRM8(e,z);}}else{u16 a=d?r_[reg]:readRM16(e),b=d?readRM16(e):r_[reg],z=a;switch(alu){case 0:z=add16(a,b);break;case 1:z=a|b;logic16(z);break;case 2:z=add16(a,b,flags_&CF?1:0);break;case 3:z=sub16(a,b,flags_&CF?1:0);break;case 4:z=a&b;logic16(z);break;case 5:z=sub16(a,b);break;case 6:z=a^b;logic16(z);break;case 7:sub16(a,b);break;}if(alu!=7){if(d)r_[reg]=z;else writeRM16(e,z);}}return e.reg?3:9;}if((op&7)==4){u8 a=get8(0),b=fetch8(),z=a;switch(alu){case 0:z=add8(a,b);break;case 1:z=a|b;logic8(z);break;case 2:z=add8(a,b,flags_&CF?1:0);break;case 3:z=sub8(a,b,flags_&CF?1:0);break;case 4:z=a&b;logic8(z);break;case 5:z=sub8(a,b);break;case 6:z=a^b;logic8(z);break;case 7:sub8(a,b);break;}if(alu!=7)set8(0,z);return 4;}if((op&7)==5){u16 a=r_[0],b=fetch16(),z=a;switch(alu){case 0:z=add16(a,b);break;case 1:z=a|b;logic16(z);break;case 2:z=add16(a,b,flags_&CF?1:0);break;case 3:z=sub16(a,b,flags_&CF?1:0);break;case 4:z=a&b;logic16(z);break;case 5:z=sub16(a,b);break;case 6:z=a^b;logic16(z);break;case 7:sub16(a,b);break;}if(alu!=7)r_[0]=z;return 4;}}

    if(op>=0x40&&op<=0x47){u16 oldcf=flags_&CF;r_[op&7]=add16(r_[op&7],1);flags_=(flags_&~CF)|oldcf;return 3;}
    if(op>=0x48&&op<=0x4f){u16 oldcf=flags_&CF;r_[op&7]=sub16(r_[op&7],1);flags_=(flags_&~CF)|oldcf;return 3;}
    if(op>=0x50&&op<=0x57){push(r_[op&7]);return 11;}
    if(op>=0x58&&op<=0x5f){r_[op&7]=pop();return 8;}
    if(op>=0x70&&op<=0x7f){s8 d=static_cast<s8>(fetch8());if(cond(op&15)){ip_=static_cast<u16>(ip_+d);return 16;}return 4;}
    if(op>=0x90&&op<=0x97){if(op!=0x90){u16 t=r_[0];r_[0]=r_[op&7];r_[op&7]=t;}return 3;}
    if(op>=0xb0&&op<=0xb7){set8(op&7,fetch8());return 4;}
    if(op>=0xb8&&op<=0xbf){r_[op&7]=fetch16();return 4;}

    switch(op){
    case 0x06:push(s_[ES]);return 10; case 0x07:s_[ES]=pop();return 8;
    case 0x0e:push(s_[CS]);return 10; case 0x16:push(s_[SS]);return 10; case 0x17:s_[SS]=pop();return 8;
    case 0x1e:push(s_[DS]);return 10; case 0x1f:s_[DS]=pop();return 8;
    case 0x27:{u8 al=get8(0),old=al;bool c=flags_&CF;if((al&15)>9||(flags_&AF)){al=static_cast<u8>(al+6);flags_|=AF;}else flags_&=~AF;if(old>0x99||c){al=static_cast<u8>(al+0x60);flags_|=CF;}else flags_&=~CF;set8(0,al);setSZP8(al);return 4;}
    case 0x2f:{u8 al=get8(0),old=al;bool c=flags_&CF;if((al&15)>9||(flags_&AF)){al=static_cast<u8>(al-6);flags_|=AF;}else flags_&=~AF;if(old>0x99||c){al=static_cast<u8>(al-0x60);flags_|=CF;}else flags_&=~CF;set8(0,al);setSZP8(al);return 4;}
    case 0x37:{u8 al=get8(0);if((al&15)>9||(flags_&AF)){r_[0]=static_cast<u16>(r_[0]+0x0106);flags_|=AF|CF;}else flags_&=~(AF|CF);set8(0,get8(0)&0x0f);return 4;}
    case 0x3f:{u8 al=get8(0);if((al&15)>9||(flags_&AF)){r_[0]=static_cast<u16>(r_[0]-0x0106);flags_|=AF|CF;}else flags_&=~(AF|CF);set8(0,get8(0)&0x0f);return 4;}
    case 0x60:case 0x61: // 80186 only: leave diagnosable rather than corrupting state
        ++unsupported_count_; return 2;
    case 0x80: case 0x81: case 0x82: case 0x83:{u8 m=fetch8();u8 sub=(m>>3)&7;EA e=decodeEA(m);bool w=(op&1)!=0;if(!w){u8 a=readRM8(e),b=fetch8(),z=a;switch(sub){case 0:z=add8(a,b);break;case 1:z=a|b;logic8(z);break;case 2:z=add8(a,b,flags_&CF?1:0);break;case 3:z=sub8(a,b,flags_&CF?1:0);break;case 4:z=a&b;logic8(z);break;case 5:z=sub8(a,b);break;case 6:z=a^b;logic8(z);break;case 7:sub8(a,b);break;}if(sub!=7)writeRM8(e,z);}else{u16 a=readRM16(e);u16 b=(op==0x83)?static_cast<u16>(static_cast<s16>(static_cast<s8>(fetch8()))):fetch16(),z=a;switch(sub){case 0:z=add16(a,b);break;case 1:z=a|b;logic16(z);break;case 2:z=add16(a,b,flags_&CF?1:0);break;case 3:z=sub16(a,b,flags_&CF?1:0);break;case 4:z=a&b;logic16(z);break;case 5:z=sub16(a,b);break;case 6:z=a^b;logic16(z);break;case 7:sub16(a,b);break;}if(sub!=7)writeRM16(e,z);}return e.reg?4:17;}
    case 0x84:case 0x85:{u8 m=fetch8();EA e=decodeEA(m);int reg=(m>>3)&7;if(op==0x84)logic8(static_cast<u8>(readRM8(e)&get8(reg)));else logic16(static_cast<u16>(readRM16(e)&r_[reg]));return e.reg?3:9;}
    case 0x86:case 0x87:{u8 m=fetch8();EA e=decodeEA(m);int reg=(m>>3)&7;if(op==0x86){u8 a=readRM8(e),b=get8(reg);writeRM8(e,b);set8(reg,a);}else{u16 a=readRM16(e),b=r_[reg];writeRM16(e,b);r_[reg]=a;}return e.reg?3:17;}
    case 0x88:case 0x89:case 0x8a:case 0x8b:{u8 m=fetch8();EA e=decodeEA(m);int reg=(m>>3)&7;bool w=op&1,d=op&2;if(!w){if(d)set8(reg,readRM8(e));else writeRM8(e,get8(reg));}else{if(d)r_[reg]=readRM16(e);else writeRM16(e,r_[reg]);}return e.reg?2:8;}
    case 0x8c:{u8 m=fetch8();EA e=decodeEA(m);writeRM16(e,s_[(m>>3)&3]);return 8;}
    case 0x8d:{u8 m=fetch8();if((m>>6)==3){++unsupported_count_;return 2;}EA e=decodeEA(m);r_[(m>>3)&7]=static_cast<u16>(e.address - (static_cast<u32>((seg_override_>=0?s_[seg_override_]:defaultSegForRM(m>>6,m&7)))<<4));return 2;}
    case 0x8e:{u8 m=fetch8();EA e=decodeEA(m);s_[(m>>3)&3]=readRM16(e);return 8;}
    case 0x8f:{u8 m=fetch8();EA e=decodeEA(m);if(((m>>3)&7)==0)writeRM16(e,pop());else ++unsupported_count_;return 8;}
    case 0x98:r_[0]=static_cast<u16>(static_cast<s16>(static_cast<s8>(get8(0))));return 2;
    case 0x99:r_[2]=(r_[0]&0x8000)?0xffff:0;return 5;
    case 0x9a:{u16 off=fetch16(),seg=fetch16();push(s_[CS]);push(ip_);s_[CS]=seg;ip_=off;return 28;}
    case 0x9b:return 3;
    case 0x9c:push(flags());return 10; case 0x9d:flags_=static_cast<u16>((pop()|2)&0x0fd7);return 8;
    case 0x9e:flags_=static_cast<u16>((flags_&~(SF|ZF|AF|PF|CF))|(get8(4)&0xd5));return 4;
    case 0x9f:set8(4,static_cast<u8>((flags()&0xd5)|0x02));return 4;
    case 0xa0:{u16 o=fetch16();set8(0,rb(linear(seg_override_>=0?s_[seg_override_]:s_[DS],o)));return 10;}
    case 0xa1:{u16 o=fetch16();r_[0]=rw(linear(seg_override_>=0?s_[seg_override_]:s_[DS],o));return 10;}
    case 0xa2:{u16 o=fetch16();wb(linear(seg_override_>=0?s_[seg_override_]:s_[DS],o),get8(0));return 10;}
    case 0xa3:{u16 o=fetch16();ww(linear(seg_override_>=0?s_[seg_override_]:s_[DS],o),r_[0]);return 10;}
    case 0xa4:case 0xa5:case 0xa6:case 0xa7:case 0xaa:case 0xab:case 0xac:case 0xad:case 0xae:case 0xaf:{
        const bool w=op&1;int delta=w?2:1;if(flags_&DF)delta=-delta;
        if(rep&&r_[1]==0)return current_rep_continuation_?0:2;
        const u16 srcseg=(seg_override_>=0)?s_[seg_override_]:s_[DS];
        if(op==0xa4){wb(linear(s_[ES],r_[7]),rb(linear(srcseg,r_[6])));r_[6]=static_cast<u16>(r_[6]+delta);r_[7]=static_cast<u16>(r_[7]+delta);}
        else if(op==0xa5){ww(linear(s_[ES],r_[7]),rw(linear(srcseg,r_[6])));r_[6]=static_cast<u16>(r_[6]+delta);r_[7]=static_cast<u16>(r_[7]+delta);}
        else if(op==0xa6){sub8(rb(linear(srcseg,r_[6])),rb(linear(s_[ES],r_[7])));r_[6]=static_cast<u16>(r_[6]+delta);r_[7]=static_cast<u16>(r_[7]+delta);}
        else if(op==0xa7){sub16(rw(linear(srcseg,r_[6])),rw(linear(s_[ES],r_[7])));r_[6]=static_cast<u16>(r_[6]+delta);r_[7]=static_cast<u16>(r_[7]+delta);}
        else if(op==0xaa){wb(linear(s_[ES],r_[7]),get8(0));r_[7]=static_cast<u16>(r_[7]+delta);}
        else if(op==0xab){ww(linear(s_[ES],r_[7]),r_[0]);r_[7]=static_cast<u16>(r_[7]+delta);}
        else if(op==0xac){set8(0,rb(linear(srcseg,r_[6])));r_[6]=static_cast<u16>(r_[6]+delta);}
        else if(op==0xad){r_[0]=rw(linear(srcseg,r_[6]));r_[6]=static_cast<u16>(r_[6]+delta);}
        else if(op==0xae){sub8(get8(0),rb(linear(s_[ES],r_[7])));r_[7]=static_cast<u16>(r_[7]+delta);}
        else{sub16(r_[0],rw(linear(s_[ES],r_[7])));r_[7]=static_cast<u16>(r_[7]+delta);}
        bool repeat=false;
        if(rep){--r_[1];repeat=r_[1]!=0;if(repeat&&(op==0xa6||op==0xa7||op==0xae||op==0xaf)){const bool z=(flags_&ZF)!=0;if((rep==1&&!z)||(rep==2&&z))repeat=false;}}
        if(repeat){ip_=instruction_start_ip_;rep_continuation_=true;}
        const int per=w?8:5;return current_rep_continuation_?per:(5+per);
    }
    case 0xa8:logic8(static_cast<u8>(get8(0)&fetch8()));return 4; case 0xa9:logic16(static_cast<u16>(r_[0]&fetch16()));return 4;
    case 0xc2:{u16 n=fetch16();ip_=pop();r_[4]=static_cast<u16>(r_[4]+n);return 20;} case 0xc3:ip_=pop();return 16;
    case 0xc4:case 0xc5:{u8 m=fetch8();EA e=decodeEA(m);int reg=(m>>3)&7;u16 off=rw(e.address),seg=rw(e.address+2);r_[reg]=off;s_[op==0xc4?ES:DS]=seg;return 16;}
    case 0xc6:case 0xc7:{u8 m=fetch8();EA e=decodeEA(m);if(op==0xc6)writeRM8(e,fetch8());else writeRM16(e,fetch16());return e.reg?4:10;}
    case 0xca:{u16 n=fetch16();ip_=pop();s_[CS]=pop();r_[4]=static_cast<u16>(r_[4]+n);return 25;} case 0xcb:ip_=pop();s_[CS]=pop();return 24;
    case 0xcc:interrupt(3);return 52; case 0xcd:{u8 v=fetch8();interrupt(v);return 51;} case 0xce:if(flags_&OF){interrupt(4);return 53;}return 4;
    case 0xcf:ip_=pop();s_[CS]=pop();flags_=static_cast<u16>((pop()|2)&0x0fd7);return 24;
    case 0xd0:case 0xd1:case 0xd2:case 0xd3:{u8 m=fetch8();EA e=decodeEA(m);u8 sub=(m>>3)&7;unsigned cnt=(op&2)?get8(1):1;if(op&1){u16 v=readRM16(e);shift16(sub,v,cnt);writeRM16(e,v);}else{u8 v=readRM8(e);shift8(sub,v,cnt);writeRM8(e,v);}return e.reg?8:20;}
    case 0xd4:{u8 base=fetch8();if(!base){interrupt(0);return 83;}u8 al=get8(0);set8(4,al/base);set8(0,al%base);setSZP8(get8(0));return 83;}
    case 0xd5:{u8 base=fetch8();u8 al=static_cast<u8>(get8(4)*base+get8(0));set8(0,al);set8(4,0);setSZP8(al);return 60;}
    case 0xd7:{u16 seg=(seg_override_>=0)?s_[seg_override_]:s_[DS];set8(0,rb(linear(seg,static_cast<u16>(r_[3]+get8(0)))));return 11;}
    case 0xe0:case 0xe1:case 0xe2:{s8 d=static_cast<s8>(fetch8());--r_[1];bool take=r_[1]!=0;if(op==0xe0)take=take&&!(flags_&ZF);else if(op==0xe1)take=take&&(flags_&ZF);if(take){ip_=static_cast<u16>(ip_+d);return 17;}return 5;}
    case 0xe3:{s8 d=static_cast<s8>(fetch8());if(r_[1]==0){ip_=static_cast<u16>(ip_+d);return 18;}return 6;}
    case 0xe4:fetch8();set8(0,0xff);return 10; case 0xe5:fetch8();r_[0]=0xffff;return 10; case 0xe6:fetch8();return 10; case 0xe7:fetch8();return 10;
    case 0xe8:{s16 d=static_cast<s16>(fetch16());push(ip_);ip_=static_cast<u16>(ip_+d);return 19;} case 0xe9:{s16 d=static_cast<s16>(fetch16());ip_=static_cast<u16>(ip_+d);return 15;} case 0xea:{u16 o=fetch16(),sg=fetch16();ip_=o;s_[CS]=sg;return 15;} case 0xeb:{s8 d=static_cast<s8>(fetch8());ip_=static_cast<u16>(ip_+d);return 15;}
    case 0xec:set8(0,0xff);return 8; case 0xed:r_[0]=0xffff;return 8; case 0xee:return 8; case 0xef:return 8;
    case 0xf4:halted_=true;return 2; case 0xf5:flags_^=CF;return 2;
    case 0xf6:case 0xf7:{u8 m=fetch8();u8 sub=(m>>3)&7;EA e=decodeEA(m);if(op==0xf6){u8 v=readRM8(e);switch(sub){case 0:logic8(static_cast<u8>(v&fetch8()));break;case 2:writeRM8(e,static_cast<u8>(~v));break;case 3:writeRM8(e,sub8(0,v));break;case 4:mul8(v);break;case 5:imul8(v);break;case 6:div8(v);break;case 7:idiv8(v);break;default:++unsupported_count_;}}else{u16 v=readRM16(e);switch(sub){case 0:logic16(static_cast<u16>(v&fetch16()));break;case 2:writeRM16(e,static_cast<u16>(~v));break;case 3:writeRM16(e,sub16(0,v));break;case 4:mul16(v);break;case 5:imul16(v);break;case 6:div16(v);break;case 7:idiv16(v);break;default:++unsupported_count_;}}return e.reg?20:30;}
    case 0xf8:flags_&=~CF;return 2; case 0xf9:flags_|=CF;return 2; case 0xfa:flags_&=~IF;return 2; case 0xfb:flags_|=IF;return 2; case 0xfc:flags_&=~DF;return 2; case 0xfd:flags_|=DF;return 2;
    case 0xfe:case 0xff:{u8 m=fetch8();u8 sub=(m>>3)&7;EA e=decodeEA(m);if(op==0xfe){u8 v=readRM8(e),cf=flags_&CF;if(sub==0)v=add8(v,1);else if(sub==1)v=sub8(v,1);else{++unsupported_count_;return 2;}flags_=(flags_&~CF)|cf;writeRM8(e,v);return 15;}u16 v=readRM16(e);switch(sub){case 0:{u16 cf=flags_&CF;v=add16(v,1);flags_=(flags_&~CF)|cf;writeRM16(e,v);break;}case 1:{u16 cf=flags_&CF;v=sub16(v,1);flags_=(flags_&~CF)|cf;writeRM16(e,v);break;}case 2:push(ip_);ip_=v;break;case 3:{u16 off=v,seg=rw(e.address+2);push(s_[CS]);push(ip_);s_[CS]=seg;ip_=off;break;}case 4:ip_=v;break;case 5:{u16 seg=rw(e.address+2);ip_=v;s_[CS]=seg;break;}case 6:push(v);break;default:++unsupported_count_;}return 20;}
    default: ++unsupported_count_; return 2;
    }
}

int I8088::step() {
    // NMI is edge-latched and accepted on an instruction boundary. Service it
    // through the normal scheduler so interrupt-entry time advances every
    // other device on the board as well. The 8088 NMI entry is 50 clocks.
    if(nmi_pending_){ nmi_pending_=false; rep_continuation_=false; interrupt(2,true); total_cycles_+=50; return 50; }
    if(halted_){total_cycles_+=2;return 2;}
    current_rep_continuation_=rep_continuation_;rep_continuation_=false;instruction_start_ip_=ip_;
    seg_override_=-1; int rep=0; int prefixCycles=0; u8 op;
    for(;;){op=fetch8();if(op==0x26){seg_override_=ES;if(!current_rep_continuation_)prefixCycles+=2;continue;}if(op==0x2e){seg_override_=CS;if(!current_rep_continuation_)prefixCycles+=2;continue;}if(op==0x36){seg_override_=SS;if(!current_rep_continuation_)prefixCycles+=2;continue;}if(op==0x3e){seg_override_=DS;if(!current_rep_continuation_)prefixCycles+=2;continue;}if(op==0xf2){rep=1;if(!current_rep_continuation_)prefixCycles+=2;continue;}if(op==0xf3){rep=2;if(!current_rep_continuation_)prefixCycles+=2;continue;}if(op==0xf0){if(!current_rep_continuation_)prefixCycles+=2;continue;}break;}
    last_opcode_=op; int c=execOpcode(op,rep)+prefixCycles; total_cycles_+=static_cast<u64>(c); return c;
}

} // namespace board_qbert
