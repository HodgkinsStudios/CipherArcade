// Created by Jacob Hodgkins
#include "Z80.h"
#include <utility>

void Jungler_Z80::connect(Read8 rd, Write8 wr, In8 in, Out8 out){rd_=std::move(rd);wr_=std::move(wr);in_=std::move(in);out_=std::move(out);}
void Jungler_Z80::reset(){
    a_=f_=b_=c_=d_=e_=h_=l_=0; a2_=f2_=b2_=c2_=d2_=e2_=h2_=l2_=0;
    ix_=iy_=0; sp_=0xffff; pc_=0; i_=r_=0; iff1_=iff2_=false; halted_=false;
    irq_=false; irq_hold_once_=false; nmi_pending_=false; im_=0; ei_delay_=0; total_cycles_=0;
}
std::uint8_t Jungler_Z80::fetch8(){ return mem(pc_++); }
std::uint8_t Jungler_Z80::fetchOp(){ std::uint8_t v=mem(pc_++); r_=(r_&0x80)|((r_+1)&0x7f); return v; }
std::uint16_t Jungler_Z80::fetch16(){ std::uint8_t lo=fetch8(),hi=fetch8(); return std::uint16_t(lo)|(std::uint16_t(hi)<<8); }
void Jungler_Z80::push16(std::uint16_t v){ memw(--sp_,std::uint8_t(v>>8)); memw(--sp_,std::uint8_t(v)); }
std::uint16_t Jungler_Z80::pop16(){ std::uint8_t lo=mem(sp_++), hi=mem(sp_++); return std::uint16_t(lo)|(std::uint16_t(hi)<<8); }
bool Jungler_Z80::parity(std::uint8_t v){ v^=v>>4; v&=0xf; return ((0x6996>>v)&1)==0; }
std::uint8_t Jungler_Z80::sz53(std::uint8_t v) const { return (v&(S|Y|X)) | (v==0?Z:0) | (parity(v)?PV:0); }
bool Jungler_Z80::cond(int y) const { switch(y&7){case 0:return !(f_&Z);case 1:return f_&Z;case 2:return !(f_&C);case 3:return f_&C;case 4:return !(f_&PV);case 5:return f_&PV;case 6:return !(f_&S);default:return f_&S;} }
std::uint8_t Jungler_Z80::inc8(std::uint8_t v){ std::uint8_t r=std::uint8_t(v+1); std::uint8_t keep=f_&C; f_=keep|(r&(S|Y|X))|(r==0?Z:0)|((v&0xf)==0xf?H:0)|(v==0x7f?PV:0); return r; }
std::uint8_t Jungler_Z80::dec8(std::uint8_t v){ std::uint8_t r=std::uint8_t(v-1); std::uint8_t keep=f_&C; f_=keep|N|(r&(S|Y|X))|(r==0?Z:0)|((v&0xf)==0?H:0)|(v==0x80?PV:0); return r; }
void Jungler_Z80::alu8(int op,std::uint8_t v){
    const std::uint8_t old=a_; const int cin=(f_&C)?1:0; std::uint16_t w; std::uint8_t r;
    switch(op&7){
    case 0: w=std::uint16_t(old)+v; r=std::uint8_t(w); f_=(r&(S|Y|X))|(r==0?Z:0)|(((old^v^r)&0x10)?H:0)|((~(old^v)&(old^r)&0x80)?PV:0)|(w>0xff?C:0); a_=r; break;
    case 1: w=std::uint16_t(old)+v+cin; r=std::uint8_t(w); f_=(r&(S|Y|X))|(r==0?Z:0)|(((old^v^r)&0x10)?H:0)|((~(old^v)&(old^r)&0x80)?PV:0)|(w>0xff?C:0); a_=r; break;
    case 2: w=std::uint16_t(old)-v; r=std::uint8_t(w); f_=N|(r&(S|Y|X))|(r==0?Z:0)|(((old^v^r)&0x10)?H:0)|(((old^v)&(old^r)&0x80)?PV:0)|(old<v?C:0); a_=r; break;
    case 3: { unsigned sub=unsigned(v)+unsigned(cin); w=std::uint16_t(unsigned(old)-sub); r=std::uint8_t(w); f_=N|(r&(S|Y|X))|(r==0?Z:0)|(((old^v^r)&0x10)?H:0)|(((old^v)&(old^r)&0x80)?PV:0)|(unsigned(old)<sub?C:0); a_=r; } break;
    case 4: a_=r=old&v; f_=sz53(r)|H; break;
    case 5: a_=r=old^v; f_=sz53(r); break;
    case 6: a_=r=old|v; f_=sz53(r); break;
    default: w=std::uint16_t(old)-v; r=std::uint8_t(w); f_=N|(r&S)|(r==0?Z:0)|(v&(Y|X))|(((old^v^r)&0x10)?H:0)|(((old^v)&(old^r)&0x80)?PV:0)|(old<v?C:0); break;
    }
}
std::uint16_t Jungler_Z80::add16(std::uint16_t a,std::uint16_t b){ std::uint32_t w=std::uint32_t(a)+b; f_=(f_&(S|Z|PV))|((w>>8)&(Y|X))|(((a^b^w)&0x1000)?H:0)|(w>0xffff?C:0); return std::uint16_t(w); }
std::uint16_t Jungler_Z80::adc16(std::uint16_t a,std::uint16_t b,bool sub){
    std::uint32_t w; std::uint16_t r; int cin=(f_&C)?1:0;
    if(!sub){w=std::uint32_t(a)+b+cin;r=std::uint16_t(w);f_=(r&0x8000?S:0)|(r==0?Z:0)|((r>>8)&(Y|X))|(((a^b^r)&0x1000)?H:0)|((~(a^b)&(a^r)&0x8000)?PV:0)|(w>0xffff?C:0);}
    else {unsigned bb=unsigned(b)+unsigned(cin);w=std::uint32_t(unsigned(a)-bb);r=std::uint16_t(w);f_=N|(r&0x8000?S:0)|(r==0?Z:0)|((r>>8)&(Y|X))|(((a^b^r)&0x1000)?H:0)|(((a^b)&(a^r)&0x8000)?PV:0)|(unsigned(a)<bb?C:0);}
    return r;
}
void Jungler_Z80::daa(){
    std::uint8_t correction=0; bool carry=(f_&C)!=0; std::uint8_t old=a_;
    if((f_&H)||(!(f_&N)&&(a_&0x0f)>9)) correction|=0x06;
    if(carry||(!(f_&N)&&a_>0x99)){correction|=0x60;carry=true;}
    if(f_&N) a_=std::uint8_t(a_-correction); else a_=std::uint8_t(a_+correction);
    f_=(f_&N)|(carry?C:0)|(((old^a_^correction)&0x10)?H:0)|(a_&(S|Y|X))|(a_==0?Z:0)|(parity(a_)?PV:0);
}

int Jungler_Z80::step(){
    int cyc=0;
    if(nmi_pending_){ nmi_pending_=false; halted_=false; iff2_=iff1_; iff1_=false; push16(pc_); pc_=0x0066; cyc=11; }
    else if(irq_ && iff1_ && ei_delay_==0){ halted_=false; iff1_=iff2_=false; push16(pc_); if(im_==2){std::uint16_t vec=(std::uint16_t(i_)<<8)|0xff; pc_=std::uint16_t(mem(vec))|(std::uint16_t(mem(vec+1))<<8);cyc=19;} else {pc_=0x0038;cyc=13;} if(irq_hold_once_){irq_=false;irq_hold_once_=false;} }
    else if(halted_){ r_=(r_&0x80)|((r_+1)&0x7f); cyc=4; }
    else { std::uint8_t op=fetchOp(); cyc=execute(op,0); }
    if(ei_delay_>0){ --ei_delay_; if(ei_delay_==0) iff1_=iff2_=true; }
    total_cycles_+=cyc; return cyc;
}

int Jungler_Z80::execute(std::uint8_t op,int pre){
    if(op==0xdd || op==0xfd){ int p=(op==0xdd)?1:2; std::uint8_t n=fetchOp(); if(n==0xdd||n==0xfd) return 4+execute(n,p); if(n==0xcb){std::int8_t d=std::int8_t(fetch8()); std::uint8_t cb=fetch8(); return executeCB(cb,p,true,d);} if(n==0xed){std::uint8_t ed=fetchOp(); return 4+executeED(ed);} return 4+execute(n,p); }
    if(op==0xcb) return executeCB(fetchOp(),0,false,0);
    if(op==0xed) return executeED(fetchOp());
    int x=op>>6, y=(op>>3)&7, z=op&7, p=y>>1, q=y&1;
    bool disp_fetched=false; std::int8_t disp=0;
    auto effHL=[&](){ if(pre){ if(!disp_fetched){disp=std::int8_t(fetch8());disp_fetched=true;} return std::uint16_t(indexValue(pre)+disp);} return hl(); };
    auto getH=[&]()->std::uint8_t {return pre?std::uint8_t(indexValue(pre)>>8):h_;};
    auto getL=[&]()->std::uint8_t {return pre?std::uint8_t(indexValue(pre)):l_;};
    auto setH=[&](std::uint8_t v){if(pre) indexRef(pre)=std::uint16_t((indexValue(pre)&0x00ff)|(std::uint16_t(v)<<8)); else h_=v;};
    auto setL=[&](std::uint8_t v){if(pre) indexRef(pre)=std::uint16_t((indexValue(pre)&0xff00)|v); else l_=v;};
    auto rr=[&](int r)->std::uint8_t {switch(r){case 0:return b_;case 1:return c_;case 2:return d_;case 3:return e_;case 4:return getH();case 5:return getL();case 6:return mem(effHL());default:return a_;}};
    auto rw=[&](int r,std::uint8_t v){switch(r){case 0:b_=v;break;case 1:c_=v;break;case 2:d_=v;break;case 3:e_=v;break;case 4:setH(v);break;case 5:setL(v);break;case 6:memw(effHL(),v);break;default:a_=v;break;}};
    auto rp=[&](int k)->std::uint16_t {switch(k){case 0:return bc();case 1:return de();case 2:return pre?indexValue(pre):hl();default:return sp_;}};
    auto setrp=[&](int k,std::uint16_t v){switch(k){case 0:setBC(v);break;case 1:setDE(v);break;case 2:if(pre)indexRef(pre)=v;else setHL(v);break;default:sp_=v;break;}};
    auto rp2=[&](int k)->std::uint16_t {if(k==3)return (std::uint16_t(a_)<<8)|f_;return rp(k);};
    auto setrp2=[&](int k,std::uint16_t v){if(k==3){a_=v>>8;f_=std::uint8_t(v);}else setrp(k,v);};
    if(x==0){
        switch(z){
        case 0:
            if(y==0) return 4;
            if(y==1){std::swap(a_,a2_);std::swap(f_,f2_);return 4;}
            if(y==2){std::int8_t d=std::int8_t(fetch8()); b_=std::uint8_t(b_-1); if(b_){pc_=std::uint16_t(pc_+d);return 13;}return 8;}
            if(y==3){std::int8_t d=std::int8_t(fetch8());pc_=std::uint16_t(pc_+d);return 12;}
            {std::int8_t d=std::int8_t(fetch8());if(cond(y-4)){pc_=std::uint16_t(pc_+d);return 12;}return 7;}
        case 1:
            if(!q){setrp(p,fetch16());return 10;} else {std::uint16_t base=pre?indexValue(pre):hl();std::uint16_t r=add16(base,rp(p));if(pre)indexRef(pre)=r;else setHL(r);return 11;}
        case 2:
            if(!q){switch(p){case 0:memw(bc(),a_);return 7;case 1:memw(de(),a_);return 7;case 2:{auto nn=fetch16();auto v=pre?indexValue(pre):hl();memw(nn,v);memw(nn+1,v>>8);return 16;}default:{auto nn=fetch16();memw(nn,a_);return 13;}}}
            else {switch(p){case 0:a_=mem(bc());return 7;case 1:a_=mem(de());return 7;case 2:{auto nn=fetch16();auto v=std::uint16_t(mem(nn))|(std::uint16_t(mem(nn+1))<<8);if(pre)indexRef(pre)=v;else setHL(v);return 16;}default:{auto nn=fetch16();a_=mem(nn);return 13;}}}
        case 3:{auto v=rp(p);setrp(p,q?std::uint16_t(v-1):std::uint16_t(v+1));return 6;}
        case 4:{auto v=rr(y);rw(y,inc8(v));return y==6?(pre?19:11):4;}
        case 5:{auto v=rr(y);rw(y,dec8(v));return y==6?(pre?19:11):4;}
        case 6:{std::uint8_t n; if(y==6&&pre){auto addr=effHL();n=fetch8();memw(addr,n);return 15;} n=fetch8();rw(y,n);return y==6?10:7;}
        case 7:
            switch(y){
            case 0:{bool c=a_&0x80;a_=std::uint8_t((a_<<1)|(c?1:0));f_=(f_&(S|Z|PV))|(a_&(Y|X))|(c?C:0);return 4;}
            case 1:{bool c=a_&1;a_=std::uint8_t((a_>>1)|(c?0x80:0));f_=(f_&(S|Z|PV))|(a_&(Y|X))|(c?C:0);return 4;}
            case 2:{bool oc=f_&C,nc=a_&0x80;a_=std::uint8_t((a_<<1)|(oc?1:0));f_=(f_&(S|Z|PV))|(a_&(Y|X))|(nc?C:0);return 4;}
            case 3:{bool oc=f_&C,nc=a_&1;a_=std::uint8_t((a_>>1)|(oc?0x80:0));f_=(f_&(S|Z|PV))|(a_&(Y|X))|(nc?C:0);return 4;}
            case 4:daa();return 4;
            case 5:a_^=0xff;f_=(f_&(S|Z|PV|C))|H|N|(a_&(Y|X));return 4;
            case 6:f_=(f_&(S|Z|PV))|(a_&(Y|X))|C;return 4;
            default:{bool oldc=f_&C;f_=(f_&(S|Z|PV))|(a_&(Y|X))|(oldc?H:0)|(oldc?0:C);return 4;}
            }
        }
    }
    if(x==1){
        if(op==0x76){halted_=true;return 4;}
        if(pre&&(y==6||z==6)){
            const auto plainRead=[&](int r)->std::uint8_t{switch(r){case 0:return b_;case 1:return c_;case 2:return d_;case 3:return e_;case 4:return h_;case 5:return l_;default:return a_;}};
            const auto plainWrite=[&](int r,std::uint8_t v){switch(r){case 0:b_=v;break;case 1:c_=v;break;case 2:d_=v;break;case 3:e_=v;break;case 4:h_=v;break;case 5:l_=v;break;default:a_=v;break;}};
            const auto addr=effHL();const std::uint8_t v=(z==6)?mem(addr):plainRead(z);if(y==6)memw(addr,v);else plainWrite(y,v);return 15;
        }
        const std::uint8_t v=rr(z);rw(y,v);if(y==6||z==6)return 7;return 4;
    }
    if(x==2){std::uint8_t v=rr(z);alu8(y,v);return z==6?(pre?15:7):4;}
    switch(z){
    case 0: if(cond(y)){pc_=pop16();return 11;}return 5;
    case 1:
        if(!q){setrp2(p,pop16());return 10;}
        switch(p){case 0:pc_=pop16();return 10;case 1:std::swap(b_,b2_);std::swap(c_,c2_);std::swap(d_,d2_);std::swap(e_,e2_);std::swap(h_,h2_);std::swap(l_,l2_);return 4;case 2:pc_=pre?indexValue(pre):hl();return 4;default:sp_=pre?indexValue(pre):hl();return 6;}
    case 2:{auto nn=fetch16();if(cond(y))pc_=nn;return 10;}
    case 3:
        switch(y){case 0:pc_=fetch16();return 10;case 2:{auto n=fetch8();portOut((std::uint16_t(a_)<<8)|n,a_);return 11;}case 3:{auto n=fetch8();a_=portIn((std::uint16_t(a_)<<8)|n);return 11;}case 4:{auto addr=sp_;auto lo=mem(addr),hi=mem(addr+1);auto v=pre?indexValue(pre):hl();memw(addr,v);memw(addr+1,v>>8);v=std::uint16_t(lo)|(std::uint16_t(hi)<<8);if(pre)indexRef(pre)=v;else setHL(v);return 19;}case 5:{auto v=de();setDE(hl());setHL(v);return 4;}case 6:iff1_=iff2_=false;ei_delay_=0;return 4;case 7:iff1_=iff2_=true;ei_delay_=2;return 4;default:return 4;}
    case 4:{auto nn=fetch16();if(cond(y)){push16(pc_);pc_=nn;return 17;}return 10;}
    case 5:
        if(!q){push16(rp2(p));return 11;}
        if(p==0){auto nn=fetch16();push16(pc_);pc_=nn;return 17;}return 4;
    case 6:alu8(y,fetch8());return 7;
    default:push16(pc_);pc_=std::uint16_t(y*8);return 11;
    }
    return 4;
}

int Jungler_Z80::executeCB(std::uint8_t op,int pre,bool indexed,std::int8_t disp){
    int x=op>>6,y=(op>>3)&7,z=op&7; std::uint16_t addr=0; std::uint8_t v;
    auto readPlain=[&](int r)->std::uint8_t{switch(r){case 0:return b_;case 1:return c_;case 2:return d_;case 3:return e_;case 4:return h_;case 5:return l_;case 6:return mem(hl());default:return a_;}};
    auto writePlain=[&](int r,std::uint8_t n){switch(r){case 0:b_=n;break;case 1:c_=n;break;case 2:d_=n;break;case 3:e_=n;break;case 4:h_=n;break;case 5:l_=n;break;case 6:memw(hl(),n);break;default:a_=n;break;}};
    if(indexed){addr=std::uint16_t(indexValue(pre)+disp);v=mem(addr);} else v=readPlain(z);
    std::uint8_t r=v; bool c=false;
    if(x==0){
        switch(y){case 0:c=v&0x80;r=std::uint8_t((v<<1)|(c?1:0));break;case 1:c=v&1;r=std::uint8_t((v>>1)|(c?0x80:0));break;case 2:{bool oc=f_&C;c=v&0x80;r=std::uint8_t((v<<1)|(oc?1:0));}break;case 3:{bool oc=f_&C;c=v&1;r=std::uint8_t((v>>1)|(oc?0x80:0));}break;case 4:c=v&0x80;r=std::uint8_t(v<<1);break;case 5:c=v&1;r=std::uint8_t((v>>1)|(v&0x80));break;case 6:c=v&0x80;r=std::uint8_t((v<<1)|1);break;default:c=v&1;r=std::uint8_t(v>>1);break;}
        f_=sz53(r)|(c?C:0);
        if(indexed){memw(addr,r);if(z!=6)writePlain(z,r);}else writePlain(z,r);
    } else if(x==1){ bool zero=(v&(1u<<y))==0; const std::uint8_t xy=indexed?std::uint8_t(addr>>8):v; f_=(f_&C)|H|(zero?(Z|PV):0)|((y==7&&!zero)?S:0)|(xy&(Y|X)); }
    else { if(x==2)r=std::uint8_t(v&~(1u<<y)); else r=std::uint8_t(v|(1u<<y)); if(indexed){memw(addr,r);if(z!=6)writePlain(z,r);}else writePlain(z,r); }
    if(indexed) return x==1?20:23;
    return z==6?(x==1?12:15):8;
}

int Jungler_Z80::executeED(std::uint8_t op){
    int x=op>>6,y=(op>>3)&7,z=op&7,p=y>>1,q=y&1;
    auto rp=[&](int k)->std::uint16_t{switch(k){case 0:return bc();case 1:return de();case 2:return hl();default:return sp_;}};
    auto setrp=[&](int k,std::uint16_t v){switch(k){case 0:setBC(v);break;case 1:setDE(v);break;case 2:setHL(v);break;default:sp_=v;break;}};
    auto setReg=[&](int r,std::uint8_t v){switch(r){case 0:b_=v;break;case 1:c_=v;break;case 2:d_=v;break;case 3:e_=v;break;case 4:h_=v;break;case 5:l_=v;break;case 7:a_=v;break;default:break;}};
    if(x==1){
        switch(z){
        case 0:{auto v=portIn(bc());if(y!=6)setReg(y,v);f_=(f_&C)|sz53(v);return 12;}
        case 1:{std::uint8_t v=(y==6)?0:([&](){switch(y){case 0:return b_;case 1:return c_;case 2:return d_;case 3:return e_;case 4:return h_;case 5:return l_;default:return a_;}})();portOut(bc(),v);return 12;}
        case 2:{auto v=adc16(hl(),rp(p),!q);setHL(v);return 15;}
        case 3:{auto nn=fetch16();if(!q){auto v=rp(p);memw(nn,v);memw(nn+1,v>>8);}else{auto v=std::uint16_t(mem(nn))|(std::uint16_t(mem(nn+1))<<8);setrp(p,v);}return 20;}
        case 4:{std::uint8_t old=a_;std::uint8_t zero=0;a_=zero;alu8(2,old);return 8;}
        case 5:pc_=pop16();iff1_=iff2_;return 14;
        case 6:{static const int modes[8]={0,0,1,2,0,0,1,2};im_=modes[y];return 8;}
        case 7:
            switch(y){case 0:i_=a_;return 9;case 1:r_=a_;return 9;case 2:a_=i_;f_=(f_&C)|(a_&(S|Y|X))|(a_==0?Z:0)|(iff2_?PV:0);return 9;case 3:a_=r_;f_=(f_&C)|(a_&(S|Y|X))|(a_==0?Z:0)|(iff2_?PV:0);return 9;case 4:{auto v=mem(hl());auto n=std::uint8_t((v>>4)|(a_<<4));a_=std::uint8_t((a_&0xf0)|(v&0x0f));memw(hl(),n);f_=(f_&C)|sz53(a_);return 18;}case 5:{auto v=mem(hl());auto n=std::uint8_t((v<<4)|(a_&0x0f));a_=std::uint8_t((a_&0xf0)|(v>>4));memw(hl(),n);f_=(f_&C)|sz53(a_);return 18;}default:return 8;}
        }
    }
    if(x==2 && y>=4 && z<=3){
        bool dec=(y&1)!=0, repeat=y>=6; int dir=dec?-1:1;
        if(z==0){ // LDI/LDD/R
            auto v=mem(hl());memw(de(),v);setHL(std::uint16_t(hl()+dir));setDE(std::uint16_t(de()+dir));setBC(std::uint16_t(bc()-1));auto sum=std::uint8_t(a_+v);f_=(f_&(S|Z|C))|(bc()?PV:0)|(sum&X)|((sum&2)?Y:0); if(repeat&&bc()){pc_-=2;return 21;}return 16;
        }
        if(z==1){ // CPI/CPD/R
            auto v=mem(hl());auto oldc=f_&C;auto r=std::uint8_t(a_-v);setHL(std::uint16_t(hl()+dir));setBC(std::uint16_t(bc()-1));const bool hf=((a_^v^r)&0x10)!=0;const std::uint8_t xy=std::uint8_t(r-(hf?1:0));f_=oldc|N|(r&S)|(r==0?Z:0)|(hf?H:0)|(bc()?PV:0)|(xy&X)|((xy&0x02)?Y:0);if(repeat&&bc()&&r){pc_-=2;return 21;}return 16;
        }
        if(z==2){ // INI/IND/R
            auto v=portIn(bc());memw(hl(),v);setHL(std::uint16_t(hl()+dir));b_=std::uint8_t(b_-1);f_=(b_?0:Z)|N|(b_&S);if(repeat&&b_){pc_-=2;return 21;}return 16;
        }
        if(z==3){ // OUTI/OUTD/R
            auto v=mem(hl());portOut(bc(),v);setHL(std::uint16_t(hl()+dir));b_=std::uint8_t(b_-1);f_=(b_?0:Z)|N|(b_&S);if(repeat&&b_){pc_-=2;return 21;}return 16;
        }
    }
    return 8;
}
