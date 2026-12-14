// Created by Jacob Hodgkins

#include "M6502.h"
namespace board_qbert {
M6502::M6502():bus_(0){reset();}
u8 M6502::rd(u16 a){return bus_?bus_->m6502Read(a):0xff;}void M6502::wr(u16 a,u8 v){if(bus_)bus_->m6502Write(a,v);}u8 M6502::f8(){return rd(pc_++);}u16 M6502::f16(){u8 l=f8(),h=f8();return static_cast<u16>(l|(h<<8));}
void M6502::push(u8 v){wr(static_cast<u16>(0x100|s_),v);--s_;}u8 M6502::pull(){++s_;return rd(static_cast<u16>(0x100|s_));}void M6502::setZN(u8 v){p_=static_cast<u8>((p_&~(Z|N))|(v?0:Z)|(v&0x80));}
void M6502::reset(){a_=x_=y_=0;s_=0xfd;p_=I|U;irq_=nmi_=false;unsupported_=0;pc_=bus_?static_cast<u16>(rd(0xfffc)|(rd(0xfffd)<<8)):0;}
void M6502::interrupt(u16 vec,bool brk){push(static_cast<u8>(pc_>>8));push(static_cast<u8>(pc_));push(static_cast<u8>((p_|U|(brk?B:0))&~(brk?0:B)));p_|=I;pc_=static_cast<u16>(rd(vec)|(rd(static_cast<u16>(vec+1))<<8));}
u16 M6502::zp(){return f8();}u16 M6502::zpx(){return static_cast<u8>(f8()+x_);}u16 M6502::zpy(){return static_cast<u8>(f8()+y_);}u16 M6502::abs(){return f16();}u16 M6502::absx(bool*c){u16 b=f16(),a=static_cast<u16>(b+x_);if(c)*c=(b&0xff00)!=(a&0xff00);return a;}u16 M6502::absy(bool*c){u16 b=f16(),a=static_cast<u16>(b+y_);if(c)*c=(b&0xff00)!=(a&0xff00);return a;}u16 M6502::indx(){u8 z=static_cast<u8>(f8()+x_);return static_cast<u16>(rd(z)|(rd(static_cast<u8>(z+1))<<8));}u16 M6502::indy(bool*c){u8 z=f8();u16 b=static_cast<u16>(rd(z)|(rd(static_cast<u8>(z+1))<<8)),a=static_cast<u16>(b+y_);if(c)*c=(b&0xff00)!=(a&0xff00);return a;}
void M6502::adc(u8 v){
    const int carryIn=(p_&C)?1:0;
    const u16 binary=static_cast<u16>(a_)+v+carryIn;
    const u8 binaryResult=static_cast<u8>(binary);
    const bool overflow=(~(a_^v)&(a_^binaryResult)&0x80)!=0;
    if(p_&D){
        int lo=(a_&0x0f)+(v&0x0f)+carryIn;
        int hi=(a_>>4)+(v>>4);
        if(lo>9){lo+=6;++hi;}
        if(hi>9)hi+=6;
        p_=static_cast<u8>((p_&~(C|V))|((hi>15)?C:0)|(overflow?V:0));
        a_=static_cast<u8>(((hi<<4)&0xf0)|(lo&0x0f));
    }else{
        p_=static_cast<u8>((p_&~(C|V))|(binary>255?C:0)|(overflow?V:0));
        a_=binaryResult;
    }
    setZN(a_);
}
void M6502::sbc(u8 v){
    const int borrow=(p_&C)?0:1;
    const int binary=static_cast<int>(a_)-static_cast<int>(v)-borrow;
    const u8 binaryResult=static_cast<u8>(binary);
    const bool overflow=((a_^binaryResult)&(a_^v)&0x80)!=0;
    if(p_&D){
        int lo=(a_&0x0f)-(v&0x0f)-borrow;
        int hi=(a_>>4)-(v>>4);
        if(lo<0){lo-=6;--hi;}
        if(hi<0)hi-=6;
        p_=static_cast<u8>((p_&~(C|V))|(binary>=0?C:0)|(overflow?V:0));
        a_=static_cast<u8>(((hi<<4)&0xf0)|(lo&0x0f));
    }else{
        p_=static_cast<u8>((p_&~(C|V))|(binary>=0?C:0)|(overflow?V:0));
        a_=binaryResult;
    }
    setZN(a_);
}
void M6502::cmp(u8 r,u8 v){u16 z=static_cast<u16>(r)-v;p_=static_cast<u8>((p_&~C)|(r>=v?C:0));setZN(static_cast<u8>(z));}
u8 M6502::asl(u8 v){p_=static_cast<u8>((p_&~C)|(v&0x80?C:0));v<<=1;setZN(v);return v;}u8 M6502::lsr(u8 v){p_=static_cast<u8>((p_&~C)|(v&1?C:0));v>>=1;setZN(v);return v;}u8 M6502::rol(u8 v){bool c=p_&C;p_=static_cast<u8>((p_&~C)|(v&0x80?C:0));v=static_cast<u8>((v<<1)|(c?1:0));setZN(v);return v;}u8 M6502::ror(u8 v){bool c=p_&C;p_=static_cast<u8>((p_&~C)|(v&1?C:0));v=static_cast<u8>((v>>1)|(c?0x80:0));setZN(v);return v;}
int M6502::branch(bool t){s8 d=static_cast<s8>(f8());if(!t)return 2;u16 o=pc_;pc_=static_cast<u16>(pc_+d);return 3+((o&0xff00)!=(pc_&0xff00));}
int M6502::step(){if(nmi_){nmi_=false;interrupt(0xfffa,false);return 7;}if(irq_&&!(p_&I)){interrupt(0xfffe,false);return 7;}u8 op=f8();bool c=false;u16 q;u8 v;switch(op){
#define LOAD(REG,ADDR,CYC) case ADDR: REG=rd(q=0); break
case 0x00:++pc_;interrupt(0xfffe,true);return 7;case 0x08:push(static_cast<u8>(p_|B|U));return 3;case 0x28:p_=static_cast<u8>((pull()|U)&~B);return 4;case 0x48:push(a_);return 3;case 0x68:a_=pull();setZN(a_);return 4;
case 0x18:p_&=~C;return 2;case 0x38:p_|=C;return 2;case 0x58:p_&=~I;return 2;case 0x78:p_|=I;return 2;case 0xb8:p_&=~V;return 2;case 0xd8:p_&=~D;return 2;case 0xf8:p_|=D;return 2;
case 0xaa:x_=a_;setZN(x_);return 2;case 0x8a:a_=x_;setZN(a_);return 2;case 0xa8:y_=a_;setZN(y_);return 2;case 0x98:a_=y_;setZN(a_);return 2;case 0xba:x_=s_;setZN(x_);return 2;case 0x9a:s_=x_;return 2;
case 0xe8:++x_;setZN(x_);return 2;case 0xc8:++y_;setZN(y_);return 2;case 0xca:--x_;setZN(x_);return 2;case 0x88:--y_;setZN(y_);return 2;
case 0x10:return branch(!(p_&N));case 0x30:return branch(p_&N);case 0x50:return branch(!(p_&V));case 0x70:return branch(p_&V);case 0x90:return branch(!(p_&C));case 0xb0:return branch(p_&C);case 0xd0:return branch(!(p_&Z));case 0xf0:return branch(p_&Z);
case 0x20:q=f16();push(static_cast<u8>((pc_-1)>>8));push(static_cast<u8>(pc_-1));pc_=q;return 6;case 0x4c:pc_=f16();return 3;case 0x6c:{u16 a=f16();u8 lo=rd(a),hi=rd(static_cast<u16>((a&0xff00)|static_cast<u8>(a+1)));pc_=static_cast<u16>(lo|(hi<<8));return 5;}case 0x60:{u8 lo=pull(),hi=pull();pc_=static_cast<u16>(((hi<<8)|lo)+1);return 6;}case 0x40:p_=static_cast<u8>((pull()|U)&~B);{u8 lo=pull(),hi=pull();pc_=static_cast<u16>(lo|(hi<<8));}return 6;
// LDA
case 0xa9:a_=f8();setZN(a_);return 2;case 0xa5:a_=rd(zp());setZN(a_);return 3;case 0xb5:a_=rd(zpx());setZN(a_);return 4;case 0xad:a_=rd(abs());setZN(a_);return 4;case 0xbd:q=absx(&c);a_=rd(q);setZN(a_);return 4+c;case 0xb9:q=absy(&c);a_=rd(q);setZN(a_);return 4+c;case 0xa1:a_=rd(indx());setZN(a_);return 6;case 0xb1:q=indy(&c);a_=rd(q);setZN(a_);return 5+c;
// LDX
case 0xa2:x_=f8();setZN(x_);return 2;case 0xa6:x_=rd(zp());setZN(x_);return 3;case 0xb6:x_=rd(zpy());setZN(x_);return 4;case 0xae:x_=rd(abs());setZN(x_);return 4;case 0xbe:q=absy(&c);x_=rd(q);setZN(x_);return 4+c;
// LDY
case 0xa0:y_=f8();setZN(y_);return 2;case 0xa4:y_=rd(zp());setZN(y_);return 3;case 0xb4:y_=rd(zpx());setZN(y_);return 4;case 0xac:y_=rd(abs());setZN(y_);return 4;case 0xbc:q=absx(&c);y_=rd(q);setZN(y_);return 4+c;
// stores
case 0x85:wr(zp(),a_);return 3;case 0x95:wr(zpx(),a_);return 4;case 0x8d:wr(abs(),a_);return 4;case 0x9d:wr(absx(),a_);return 5;case 0x99:wr(absy(),a_);return 5;case 0x81:wr(indx(),a_);return 6;case 0x91:wr(indy(),a_);return 6;
case 0x86:wr(zp(),x_);return 3;case 0x96:wr(zpy(),x_);return 4;case 0x8e:wr(abs(),x_);return 4;case 0x84:wr(zp(),y_);return 3;case 0x94:wr(zpx(),y_);return 4;case 0x8c:wr(abs(),y_);return 4;
// ORA
case 0x09:a_|=f8();setZN(a_);return 2;case 0x05:a_|=rd(zp());setZN(a_);return 3;case 0x15:a_|=rd(zpx());setZN(a_);return 4;case 0x0d:a_|=rd(abs());setZN(a_);return 4;case 0x1d:q=absx(&c);a_|=rd(q);setZN(a_);return 4+c;case 0x19:q=absy(&c);a_|=rd(q);setZN(a_);return 4+c;case 0x01:a_|=rd(indx());setZN(a_);return 6;case 0x11:q=indy(&c);a_|=rd(q);setZN(a_);return 5+c;
// AND
case 0x29:a_&=f8();setZN(a_);return 2;case 0x25:a_&=rd(zp());setZN(a_);return 3;case 0x35:a_&=rd(zpx());setZN(a_);return 4;case 0x2d:a_&=rd(abs());setZN(a_);return 4;case 0x3d:q=absx(&c);a_&=rd(q);setZN(a_);return 4+c;case 0x39:q=absy(&c);a_&=rd(q);setZN(a_);return 4+c;case 0x21:a_&=rd(indx());setZN(a_);return 6;case 0x31:q=indy(&c);a_&=rd(q);setZN(a_);return 5+c;
// EOR
case 0x49:a_^=f8();setZN(a_);return 2;case 0x45:a_^=rd(zp());setZN(a_);return 3;case 0x55:a_^=rd(zpx());setZN(a_);return 4;case 0x4d:a_^=rd(abs());setZN(a_);return 4;case 0x5d:q=absx(&c);a_^=rd(q);setZN(a_);return 4+c;case 0x59:q=absy(&c);a_^=rd(q);setZN(a_);return 4+c;case 0x41:a_^=rd(indx());setZN(a_);return 6;case 0x51:q=indy(&c);a_^=rd(q);setZN(a_);return 5+c;
// ADC
case 0x69:adc(f8());return 2;case 0x65:adc(rd(zp()));return 3;case 0x75:adc(rd(zpx()));return 4;case 0x6d:adc(rd(abs()));return 4;case 0x7d:q=absx(&c);adc(rd(q));return 4+c;case 0x79:q=absy(&c);adc(rd(q));return 4+c;case 0x61:adc(rd(indx()));return 6;case 0x71:q=indy(&c);adc(rd(q));return 5+c;
// SBC
case 0xe9:case 0xeb:sbc(f8());return 2;case 0xe5:sbc(rd(zp()));return 3;case 0xf5:sbc(rd(zpx()));return 4;case 0xed:sbc(rd(abs()));return 4;case 0xfd:q=absx(&c);sbc(rd(q));return 4+c;case 0xf9:q=absy(&c);sbc(rd(q));return 4+c;case 0xe1:sbc(rd(indx()));return 6;case 0xf1:q=indy(&c);sbc(rd(q));return 5+c;
// compare
case 0xc9:cmp(a_,f8());return 2;case 0xc5:cmp(a_,rd(zp()));return 3;case 0xd5:cmp(a_,rd(zpx()));return 4;case 0xcd:cmp(a_,rd(abs()));return 4;case 0xdd:q=absx(&c);cmp(a_,rd(q));return 4+c;case 0xd9:q=absy(&c);cmp(a_,rd(q));return 4+c;case 0xc1:cmp(a_,rd(indx()));return 6;case 0xd1:q=indy(&c);cmp(a_,rd(q));return 5+c;case 0xe0:cmp(x_,f8());return 2;case 0xe4:cmp(x_,rd(zp()));return 3;case 0xec:cmp(x_,rd(abs()));return 4;case 0xc0:cmp(y_,f8());return 2;case 0xc4:cmp(y_,rd(zp()));return 3;case 0xcc:cmp(y_,rd(abs()));return 4;
// BIT
case 0x24:v=rd(zp());p_=static_cast<u8>((p_&~(Z|N|V))|((a_&v)?0:Z)|(v&(N|V)));return 3;case 0x2c:v=rd(abs());p_=static_cast<u8>((p_&~(Z|N|V))|((a_&v)?0:Z)|(v&(N|V)));return 4;
// INC DEC memory
case 0xe6:q=zp();v=static_cast<u8>(rd(q)+1);wr(q,v);setZN(v);return 5;case 0xf6:q=zpx();v=static_cast<u8>(rd(q)+1);wr(q,v);setZN(v);return 6;case 0xee:q=abs();v=static_cast<u8>(rd(q)+1);wr(q,v);setZN(v);return 6;case 0xfe:q=absx();v=static_cast<u8>(rd(q)+1);wr(q,v);setZN(v);return 7;
case 0xc6:q=zp();v=static_cast<u8>(rd(q)-1);wr(q,v);setZN(v);return 5;case 0xd6:q=zpx();v=static_cast<u8>(rd(q)-1);wr(q,v);setZN(v);return 6;case 0xce:q=abs();v=static_cast<u8>(rd(q)-1);wr(q,v);setZN(v);return 6;case 0xde:q=absx();v=static_cast<u8>(rd(q)-1);wr(q,v);setZN(v);return 7;
// shifts
case 0x0a:a_=asl(a_);return 2;case 0x06:q=zp();v=asl(rd(q));wr(q,v);return 5;case 0x16:q=zpx();v=asl(rd(q));wr(q,v);return 6;case 0x0e:q=abs();v=asl(rd(q));wr(q,v);return 6;case 0x1e:q=absx();v=asl(rd(q));wr(q,v);return 7;
case 0x4a:a_=lsr(a_);return 2;case 0x46:q=zp();v=lsr(rd(q));wr(q,v);return 5;case 0x56:q=zpx();v=lsr(rd(q));wr(q,v);return 6;case 0x4e:q=abs();v=lsr(rd(q));wr(q,v);return 6;case 0x5e:q=absx();v=lsr(rd(q));wr(q,v);return 7;
case 0x2a:a_=rol(a_);return 2;case 0x26:q=zp();v=rol(rd(q));wr(q,v);return 5;case 0x36:q=zpx();v=rol(rd(q));wr(q,v);return 6;case 0x2e:q=abs();v=rol(rd(q));wr(q,v);return 6;case 0x3e:q=absx();v=rol(rd(q));wr(q,v);return 7;
case 0x6a:a_=ror(a_);return 2;case 0x66:q=zp();v=ror(rd(q));wr(q,v);return 5;case 0x76:q=zpx();v=ror(rd(q));wr(q,v);return 6;case 0x6e:q=abs();v=ror(rd(q));wr(q,v);return 6;case 0x7e:q=absx();v=ror(rd(q));wr(q,v);return 7;
case 0xea:return 2;
// common NMOS undocumented NOPs: preserve synchronization if encountered
case 0x1a:case 0x3a:case 0x5a:case 0x7a:case 0xda:case 0xfa:return 2;case 0x80:case 0x82:case 0x89:case 0xc2:case 0xe2:f8();return 2;case 0x04:case 0x44:case 0x64:zp();return 3;case 0x14:case 0x34:case 0x54:case 0x74:case 0xd4:case 0xf4:zpx();return 4;case 0x0c:abs();return 4;case 0x1c:case 0x3c:case 0x5c:case 0x7c:case 0xdc:case 0xfc:absx();return 4;
default:++unsupported_;return 2;}
#undef LOAD
}
}
