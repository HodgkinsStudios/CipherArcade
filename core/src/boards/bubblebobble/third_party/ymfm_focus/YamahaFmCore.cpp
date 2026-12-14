#include "YamahaFmCore.h"
#include <algorithm>

namespace board_bubblebobble { namespace ymfocus {
namespace {
static const unsigned kOpnOff[4]={0,8,4,12};
static const unsigned kOplOps[9][2]={{0,3},{1,4},{2,5},{6,9},{7,10},{8,11},{12,15},{13,16},{14,17}};
static const unsigned kOplOff[18]={0,1,2,3,4,5,8,9,10,11,12,13,16,17,18,19,20,21};
}

YamahaFmCore::YamahaFmCore(Kind k):kind_(k){ reset(); }
uint32_t YamahaFmCore::bit(uint32_t v,unsigned s,unsigned n){return (v>>s)&((1u<<n)-1u);}
int32_t YamahaFmCore::clamp32(int32_t v,int32_t lo,int32_t hi){return v<lo?lo:(v>hi?hi:v);}
uint8_t YamahaFmCore::effectiveRate(uint32_t raw,uint32_t ksr){return raw?uint8_t(std::min<uint32_t>(raw+ksr,63)):0;}

uint32_t YamahaFmCore::attenuationIncrement(uint32_t rate,uint32_t index){
    static const uint32_t t[64]={
        0x00000000,0x00000000,0x10101010,0x10101010,
        0x10101010,0x10101010,0x11101110,0x11101110,
        0x10101010,0x10111010,0x11101110,0x11111110,
        0x10101010,0x10111010,0x11101110,0x11111110,
        0x10101010,0x10111010,0x11101110,0x11111110,
        0x10101010,0x10111010,0x11101110,0x11111110,
        0x10101010,0x10111010,0x11101110,0x11111110,
        0x10101010,0x10111010,0x11101110,0x11111110,
        0x10101010,0x10111010,0x11101110,0x11111110,
        0x10101010,0x10111010,0x11101110,0x11111110,
        0x10101010,0x10111010,0x11101110,0x11111110,
        0x10101010,0x10111010,0x11101110,0x11111110,
        0x11111111,0x21112111,0x21212121,0x22212221,
        0x22222222,0x42224222,0x42424242,0x44424442,
        0x44444444,0x84448444,0x84848484,0x88848884,
        0x88888888,0x88888888,0x88888888,0x88888888};
    return bit(t[std::min(rate,63u)],4*(index&7),4);
}

int32_t YamahaFmCore::detuneAdjustment(uint32_t dt,uint32_t kc){
    static const uint8_t tab[32][4]={
      {0,0,1,2},{0,0,1,2},{0,0,1,2},{0,0,1,2},{0,1,2,2},{0,1,2,3},{0,1,2,3},{0,1,2,3},
      {0,1,2,4},{0,1,3,4},{0,1,3,4},{0,1,3,5},{0,2,4,5},{0,2,4,6},{0,2,4,6},{0,2,5,7},
      {0,2,5,8},{0,3,6,8},{0,3,6,9},{0,3,7,10},{0,4,8,11},{0,4,8,12},{0,4,9,13},{0,5,10,14},
      {0,5,11,16},{0,6,12,17},{0,6,13,19},{0,7,14,20},{0,8,16,22},{0,8,16,22},{0,8,16,22},{0,8,16,22}};
    int32_t r=tab[kc&31][dt&3]; return (dt&4)?-r:r;
}

int16_t YamahaFmCore::roundtripFp(int32_t v){
    if(v<-32768) return -32768;
    if(v>32767) return 32767;
    uint32_t scan=uint32_t(v^(v>>31));
    int lz=scan?__builtin_clz(scan<<17):32;
    int exp=std::max(7-lz,1)-1;
    int32_t mask=(1<<exp)-1;
    return int16_t(v&~mask);
}

int32_t YamahaFmCore::sineVolume(uint32_t p,uint32_t att){
    // Exact YMFM/Yamaha logarithmic sine + attenuation path. The sine table
    // is the die-derived 1/4-wave attenuation table; the power table is the
    // Yamaha log-to-linear mantissa table. Both operate in 5.8 attenuation.
    static const uint16_t sinAtt[256]={
        0x859,0x6c3,0x607,0x58b,0x52e,0x4e4,0x4a6,0x471,0x443,0x41a,0x3f5,0x3d3,0x3b5,0x398,0x37e,0x365,
        0x34e,0x339,0x324,0x311,0x2ff,0x2ed,0x2dc,0x2cd,0x2bd,0x2af,0x2a0,0x293,0x286,0x279,0x26d,0x261,
        0x256,0x24b,0x240,0x236,0x22c,0x222,0x218,0x20f,0x206,0x1fd,0x1f5,0x1ec,0x1e4,0x1dc,0x1d4,0x1cd,
        0x1c5,0x1be,0x1b7,0x1b0,0x1a9,0x1a2,0x19b,0x195,0x18f,0x188,0x182,0x17c,0x177,0x171,0x16b,0x166,
        0x160,0x15b,0x155,0x150,0x14b,0x146,0x141,0x13c,0x137,0x133,0x12e,0x129,0x125,0x121,0x11c,0x118,
        0x114,0x10f,0x10b,0x107,0x103,0x0ff,0x0fb,0x0f8,0x0f4,0x0f0,0x0ec,0x0e9,0x0e5,0x0e2,0x0de,0x0db,
        0x0d7,0x0d4,0x0d1,0x0cd,0x0ca,0x0c7,0x0c4,0x0c1,0x0be,0x0bb,0x0b8,0x0b5,0x0b2,0x0af,0x0ac,0x0a9,
        0x0a7,0x0a4,0x0a1,0x09f,0x09c,0x099,0x097,0x094,0x092,0x08f,0x08d,0x08a,0x088,0x086,0x083,0x081,
        0x07f,0x07d,0x07a,0x078,0x076,0x074,0x072,0x070,0x06e,0x06c,0x06a,0x068,0x066,0x064,0x062,0x060,
        0x05e,0x05c,0x05b,0x059,0x057,0x055,0x053,0x052,0x050,0x04e,0x04d,0x04b,0x04a,0x048,0x046,0x045,
        0x043,0x042,0x040,0x03f,0x03e,0x03c,0x03b,0x039,0x038,0x037,0x035,0x034,0x033,0x031,0x030,0x02f,
        0x02e,0x02d,0x02b,0x02a,0x029,0x028,0x027,0x026,0x025,0x024,0x023,0x022,0x021,0x020,0x01f,0x01e,
        0x01d,0x01c,0x01b,0x01a,0x019,0x018,0x017,0x017,0x016,0x015,0x014,0x014,0x013,0x012,0x011,0x011,
        0x010,0x00f,0x00f,0x00e,0x00d,0x00d,0x00c,0x00c,0x00b,0x00a,0x00a,0x009,0x009,0x008,0x008,0x007,
        0x007,0x007,0x006,0x006,0x005,0x005,0x005,0x004,0x004,0x004,0x003,0x003,0x003,0x002,0x002,0x002,
        0x002,0x001,0x001,0x001,0x001,0x001,0x001,0x001,0x000,0x000,0x000,0x000,0x000,0x000,0x000,0x000
    };
    static const uint16_t powerMant[256]={
        0x3fa,0x3f5,0x3ef,0x3ea,0x3e4,0x3df,0x3da,0x3d4,0x3cf,0x3c9,0x3c4,0x3bf,0x3b9,0x3b4,0x3ae,0x3a9,
        0x3a4,0x39f,0x399,0x394,0x38f,0x38a,0x384,0x37f,0x37a,0x375,0x370,0x36a,0x365,0x360,0x35b,0x356,
        0x351,0x34c,0x347,0x342,0x33d,0x338,0x333,0x32e,0x329,0x324,0x31f,0x31a,0x315,0x310,0x30b,0x306,
        0x302,0x2fd,0x2f8,0x2f3,0x2ee,0x2e9,0x2e5,0x2e0,0x2db,0x2d6,0x2d2,0x2cd,0x2c8,0x2c4,0x2bf,0x2ba,
        0x2b5,0x2b1,0x2ac,0x2a8,0x2a3,0x29e,0x29a,0x295,0x291,0x28c,0x288,0x283,0x27f,0x27a,0x276,0x271,
        0x26d,0x268,0x264,0x25f,0x25b,0x257,0x252,0x24e,0x249,0x245,0x241,0x23c,0x238,0x234,0x230,0x22b,
        0x227,0x223,0x21e,0x21a,0x216,0x212,0x20e,0x209,0x205,0x201,0x1fd,0x1f9,0x1f5,0x1f0,0x1ec,0x1e8,
        0x1e4,0x1e0,0x1dc,0x1d8,0x1d4,0x1d0,0x1cc,0x1c8,0x1c4,0x1c0,0x1bc,0x1b8,0x1b4,0x1b0,0x1ac,0x1a8,
        0x1a4,0x1a0,0x19c,0x199,0x195,0x191,0x18d,0x189,0x185,0x181,0x17e,0x17a,0x176,0x172,0x16f,0x16b,
        0x167,0x163,0x160,0x15c,0x158,0x154,0x151,0x14d,0x149,0x146,0x142,0x13e,0x13b,0x137,0x134,0x130,
        0x12c,0x129,0x125,0x122,0x11e,0x11b,0x117,0x114,0x110,0x10c,0x109,0x106,0x102,0x0ff,0x0fb,0x0f8,
        0x0f4,0x0f1,0x0ed,0x0ea,0x0e7,0x0e3,0x0e0,0x0dc,0x0d9,0x0d6,0x0d2,0x0cf,0x0cc,0x0c8,0x0c5,0x0c2,
        0x0be,0x0bb,0x0b8,0x0b5,0x0b1,0x0ae,0x0ab,0x0a8,0x0a4,0x0a1,0x09e,0x09b,0x098,0x094,0x091,0x08e,
        0x08b,0x088,0x085,0x082,0x07e,0x07b,0x078,0x075,0x072,0x06f,0x06c,0x069,0x066,0x063,0x060,0x05d,
        0x05a,0x057,0x054,0x051,0x04e,0x04b,0x048,0x045,0x042,0x03f,0x03c,0x039,0x036,0x033,0x030,0x02d,
        0x02a,0x028,0x025,0x022,0x01f,0x01c,0x019,0x016,0x014,0x011,0x00e,0x00b,0x008,0x006,0x003,0x000
    };
    uint32_t phase=p&1023u;
    uint32_t sinIndex=phase;
    if(phase&0x100u) sinIndex=~sinIndex;
    const uint32_t total=sinAtt[sinIndex&0xffu]+att;
    if((total>>8)>=16u) return 0;
    const uint32_t mag=((uint32_t(powerMant[total&0xffu])|0x400u)<<2)>>(total>>8);
    return (phase&0x200u)?-int32_t(mag):int32_t(mag);
}

uint32_t YamahaFmCore::oplKsl(uint32_t block,uint32_t f4){
    static const uint8_t a[16]={0,24,32,37,40,43,45,47,48,50,51,52,53,54,55,56};
    int r=int(a[f4&15])-8*int(block^7u);return r>0?uint32_t(r):0u;
}

void YamahaFmCore::reset(){
    prescale_=(kind_==OPN_YM2203)?6:4; regs_.fill(0);opnHighLatch_.fill(0);opnMultiHighLatch_.fill(0);
    for(auto& o:ops_) o=Operator();
    fb0_.fill(0);fb1_.fill(0);fbIn_.fill(0);
    envCounter_=0;oplAmCounter_=oplPmCounter_=0;oplNoise_=1;
}

void YamahaFmCore::setPrescale(unsigned p){if(kind_==OPN_YM2203&&(p==6||p==3||p==2))prescale_=p;}

void YamahaFmCore::setKey(unsigned ch,unsigned logical,bool on,unsigned source){
    if(kind_==OPN_YM2203){
        if(ch>=3||logical>=4) return;
        unsigned idx=ch*4+logical;
        uint8_t m=uint8_t(1u<<source);ops_[idx].keyLive=uint8_t((ops_[idx].keyLive&~m)|(on?m:0));
    }else{
        if(ch>=9||logical>=2) return;
        unsigned idx=kOplOps[ch][logical];
        uint8_t m=uint8_t(1u<<source);ops_[idx].keyLive=uint8_t((ops_[idx].keyLive&~m)|(on?m:0));
    }
}

void YamahaFmCore::write(uint8_t r,uint8_t d){
    if(kind_==OPN_YM2203){
        if(r>=0xa4&&r<=0xa6){opnHighLatch_[r-0xa4]=d&0x3f;return;}
        if(r>=0xac&&r<=0xae){opnMultiHighLatch_[r-0xac]=d&0x3f;return;}
        regs_[r]=d;
        if(r>=0xa0&&r<=0xa2)regs_[r+4]=opnHighLatch_[r-0xa0];
        if(r>=0xa8&&r<=0xaa)regs_[r+4]=opnMultiHighLatch_[r-0xa8];
        if(r==0x28){unsigned ch=d&3u;if(ch<3)for(unsigned op=0;op<4;op++)setKey(ch,op,(d&(0x10u<<op))!=0,0);}
    }else{
        uint8_t old=regs_[r];
        if(r==0x04 && (d&0x80)) regs_[r]=uint8_t(old|0x80u);
        else regs_[r]=d;
        if(r>=0xb0&&r<=0xb8&&((old^d)&0x20)){unsigned ch=r-0xb0;for(unsigned op=0;op<2;op++)setKey(ch,op,(d&0x20)!=0,0);}
        if(r==0xbd){
            if(d&0x20){setKey(6,0,d&0x10,1);setKey(6,1,d&0x10,1);setKey(7,0,d&0x01,1);setKey(7,1,d&0x08,1);setKey(8,0,d&0x04,1);setKey(8,1,d&0x02,1);}
            else if(old&0x20){for(unsigned ch=6;ch<9;ch++)for(unsigned op=0;op<2;op++)setKey(ch,op,false,1);}
        }
    }
}

void YamahaFmCore::timerAOverflow(){
    if(kind_==OPN_YM2203 && bit(regs_[0x27],6,2)==2){for(unsigned op=0;op<4;op++)setKey(2,op,true,2);}
    if(kind_==OPL_YM3526 && (regs_[0x08]&0x80)){for(unsigned ch=0;ch<9;ch++)for(unsigned op=0;op<2;op++)setKey(ch,op,true,2);}
}

void YamahaFmCore::startAttack(Operator& o,const Cache& c,bool restart){
    if(o.stage==ATTACK) return;
    o.stage=ATTACK;
    if(!restart) o.phase=0;
    if(c.ssgEnable&&!restart)o.ssgInvert=bit(c.ssgMode,2);
    if(c.rate[ATTACK]>=62)o.env=0;
}
void YamahaFmCore::startRelease(Operator& o){
    if(o.stage>=RELEASE) return;
    o.stage=RELEASE;
    if(o.ssgInvert){o.env=uint16_t((0x200-o.env)&0x3ff);o.ssgInvert=0;}
}
void YamahaFmCore::applyKey(Operator& o,const Cache& c){
    uint8_t k=o.keyLive?1:0;if(k!=o.keyState){o.keyState=k;if(k)startAttack(o,c,false);else startRelease(o);}
}

void YamahaFmCore::clockSsgEg(Operator& o,const Cache& c){
    if(!c.ssgEnable){o.ssgInvert=0;return;}if(!(o.env&0x200))return;
    uint32_t mode=c.ssgMode;
    if(mode&1){o.ssgInvert=uint8_t(bit(mode,2)^bit(mode,1));if(o.stage!=ATTACK)o.env=o.ssgInvert?0x200:0x3ff;}
    else{o.ssgInvert^=uint8_t(bit(mode,1));if(o.stage==DECAY||o.stage==SUSTAIN)startAttack(o,c,true);if(!bit(mode,1))o.phase=0;}
    if(o.stage==RELEASE)o.env=0x3ff;
}

void YamahaFmCore::clockEnvelope(Operator& o,const Cache& c){
    if(o.stage==ATTACK&&o.env==0)o.stage=DECAY;
    if(o.stage==DECAY&&o.env>=c.sustain)o.stage=SUSTAIN;
    uint32_t rate=c.rate[o.stage];uint32_t shift=rate>>2;uint32_t counter=envCounter_>>2;counter<<=shift;
    if(bit(counter,0,11)!=0)return;
    uint32_t rb=bit(counter,(shift<=11)?11:shift,3);uint32_t inc=attenuationIncrement(rate,rb);
    if(o.stage==ATTACK){if(rate<62)o.env=uint16_t(int32_t(o.env)+((~int32_t(o.env)*int32_t(inc))>>4));}
    else{
        if(!c.ssgEnable)o.env=uint16_t(std::min<uint32_t>(0x3ff,uint32_t(o.env)+inc));
        else if(o.env<0x200)o.env=uint16_t(std::min<uint32_t>(0x3ff,uint32_t(o.env)+4*inc));
    }
}

void YamahaFmCore::clockOperator(Operator& o,const Cache& c){
    applyKey(o,c);clockSsgEg(o,c);
    if((envCounter_&3)==0)clockEnvelope(o,c);
    o.phase+=c.phaseStep;
}

int32_t YamahaFmCore::computeVolume(const Operator& o,const Cache& c,uint32_t phase,uint32_t am) const{
    if(o.env>0x380) return 0;
    uint32_t e=o.env;
    if(c.ssgEnable&&o.ssgInvert)e=(0x200-e)&0x3ff;
    if(c.amEnable) e+=am;
    e+=c.totalLevel;
    e=std::min(e,0x3ffu);
    return sineVolume(phase,(e<<2));
}

YamahaFmCore::Cache YamahaFmCore::opnCache(unsigned ch,unsigned lop) const{
    Cache c;unsigned off=kOpnOff[lop]+ch;unsigned bf=(unsigned(regs_[0xa4+ch]&0x3f)<<8)|regs_[0xa0+ch];
    bool multi=bit(regs_[0x27],6,2)!=0;
    if(multi&&ch==2){int n=-1;if(lop==0)n=1;else if(lop==1)n=2;else if(lop==2)n=0;if(n>=0)bf=(unsigned(regs_[0xac+n]&0x3f)<<8)|regs_[0xa8+n];}
    unsigned f=bf&0x7ff,block=(bf>>11)&7;unsigned kc=bit(bf,10,4)<<1;kc|=bit(0xfe80,bit(bf,7,4));
    uint8_t dtmul=regs_[0x30+off];int32_t step=int32_t(((f<<1)<<block)>>2)+detuneAdjustment(bit(dtmul,4,3),kc);step&=0x1ffff;
    unsigned mul=(dtmul&15)*2;if(!mul)mul=1;c.phaseStep=(uint32_t(step)*mul)>>1;
    c.totalLevel=unsigned(regs_[0x40+off]&0x7f)<<3;unsigned sl=regs_[0x80+off]>>4;sl|=(sl+1)&0x10;c.sustain=sl<<5;
    unsigned ksr=kc>>(bit(regs_[0x50+off],6,2)^3);c.rate[ATTACK]=effectiveRate((regs_[0x50+off]&31)*2,ksr);c.rate[DECAY]=effectiveRate((regs_[0x60+off]&31)*2,ksr);c.rate[SUSTAIN]=effectiveRate((regs_[0x70+off]&31)*2,ksr);c.rate[RELEASE]=effectiveRate((regs_[0x80+off]&15)*4+2,ksr);
    c.ssgEnable=bit(regs_[0x90+off],3);c.ssgMode=regs_[0x90+off]&7;c.amEnable=0;return c;
}

YamahaFmCore::Cache YamahaFmCore::oplCache(unsigned ch,unsigned lop) const{
    Cache c;unsigned op=kOplOps[ch][lop],off=kOplOff[op];unsigned bf=(unsigned(regs_[0xb0+ch]&31)<<8)|regs_[0xa0+ch];unsigned f=bf&0x3ff,block=(bf>>10)&7;
    uint8_t m=regs_[0x20+off];unsigned kc=(block<<1)|bit(f,9-bit(regs_[0x08],6));unsigned mult=m&15;unsigned em=((mult&0xe)|bit(0xc2aa,mult))*2;if(!em)em=1;
    // PM adjustment is supplied in output clock; cache base phase here.
    c.phaseStep=(((f<<2)<<block)>>2)*em>>1;
    unsigned tl=regs_[0x40+off]&63;unsigned ksl=bit(regs_[0x40+off],6,2);ksl=bit(ksl,1)|(bit(ksl,0)<<1);c.totalLevel=tl<<3;if(ksl)c.totalLevel+=oplKsl(block,bit(f,6,4))<<ksl;
    unsigned sl=regs_[0x80+off]>>4;sl|=(sl+1)&0x10;c.sustain=sl<<5;unsigned ksr=kc>>(2*(bit(m,4)^1));c.rate[ATTACK]=effectiveRate(bit(regs_[0x60+off],4,4)*4,ksr);c.rate[DECAY]=effectiveRate(bit(regs_[0x60+off],0,4)*4,ksr);c.rate[SUSTAIN]=bit(m,5)?0:effectiveRate(bit(regs_[0x80+off],0,4)*4,ksr);c.rate[RELEASE]=effectiveRate(bit(regs_[0x80+off],0,4)*4,ksr);c.amEnable=bit(m,7);return c;
}

int32_t YamahaFmCore::outputOpnChannel(unsigned ch){
    Cache c[4];for(unsigned i=0;i<4;i++)c[i]=opnCache(ch,i);
    // feedback pipeline advances before the current source sample
    fb0_[ch]=fb1_[ch];fb1_[ch]=fbIn_[ch];for(unsigned i=0;i<4;i++)clockOperator(ops_[ch*4+i],c[i]);
    unsigned fb=bit(regs_[0xb0+ch],3,3);int32_t mod=fb?((int32_t(fb0_[ch])+fb1_[ch])>>(10-fb)):0;
    int32_t o[8]={0};o[1]=computeVolume(ops_[ch*4],c[0],(ops_[ch*4].phase>>10)+mod,0);fbIn_[ch]=int16_t(o[1]);
    static const uint16_t alg[8]={
      uint16_t(1|(2<<1)|(3<<4)),uint16_t(0|(5<<1)|(3<<4)),uint16_t(0|(2<<1)|(6<<4)),uint16_t(1|(0<<1)|(7<<4)),
      uint16_t(1|(0<<1)|(3<<4)|(1<<8)),uint16_t(1|(1<<1)|(1<<4)|(1<<8)|(1<<9)),uint16_t(1|(0<<1)|(0<<4)|(1<<8)|(1<<9)),uint16_t((1<<7)|(1<<8)|(1<<9))};
    uint16_t a=alg[regs_[0xb0+ch]&7];
    o[2]=computeVolume(ops_[ch*4+1],c[1],(ops_[ch*4+1].phase>>10)+(o[a&1]>>1),0);o[5]=o[1]+o[2];
    o[3]=computeVolume(ops_[ch*4+2],c[2],(ops_[ch*4+2].phase>>10)+(o[(a>>1)&7]>>1),0);o[6]=o[1]+o[3];o[7]=o[2]+o[3];
    int32_t res=computeVolume(ops_[ch*4+3],c[3],(ops_[ch*4+3].phase>>10)+(o[(a>>4)&7]>>1),0);
    if(a&(1<<7)) res=clamp32(res+o[1],-32768,32767);
    if(a&(1<<8)) res=clamp32(res+o[2],-32768,32767);
    if(a&(1<<9)) res=clamp32(res+o[3],-32768,32767);
    return res;
}

void YamahaFmCore::clockOplLfo(int32_t& pm,uint32_t& am){
    // Exact YMFM OPL noise/LFO stepping. Noise is a 24-bit shift register
    // with the live output in bit 23. AM is a 210*64-clock triangle and PM
    // follows the eight-step Yamaha phase scale.
    oplNoise_<<=1;
    oplNoise_|=bit(oplNoise_,23)^bit(oplNoise_,9)^bit(oplNoise_,8)^bit(oplNoise_,1);
    oplNoise_&=0x00ffffffu;
    if(!oplNoise_) oplNoise_=1;

    const uint32_t amCounter=oplAmCounter_++;
    if(amCounter>=210u*64u-1u) oplAmCounter_=0;
    const uint32_t amShift=9u-2u*bit(regs_[0xbd],7);
    am=((amCounter<105u*64u)?amCounter:(210u*64u+63u-amCounter))>>amShift;

    const uint32_t pmCounter=oplPmCounter_++;
    static const int8_t pmScale[8]={8,4,0,-4,-8,-4,0,4};
    pm=pmScale[bit(pmCounter,10,3)]>>(bit(regs_[0xbd],6)^1u);
}

int32_t YamahaFmCore::outputOplChannel(unsigned ch,int32_t pm,uint32_t am){
    Cache cm=oplCache(ch,0),cc=oplCache(ch,1);unsigned mo=kOplOps[ch][0],co=kOplOps[ch][1];
    // PM changes phase step only when operator VIB is enabled.
    auto pmstep=[&](Cache& c,unsigned opnum){unsigned ro=kOplOff[opnum];if(!(regs_[0x20+ro]&0x40))return;unsigned bf=(unsigned(regs_[0xb0+ch]&31)<<8)|regs_[0xa0+ch];unsigned f=(bf&0x3ff)<<2;f=(f+((pm*int(bit(bf,7,3)))>>1))&0xfff;unsigned block=bit(bf,10,3);unsigned mul=regs_[0x20+ro]&15;unsigned em=((mul&0xe)|bit(0xc2aa,mul))*2;if(!em)em=1;c.phaseStep=((f<<block)>>2)*em>>1;};pmstep(cm,mo);pmstep(cc,co);
    fb0_[ch]=fb1_[ch];fb1_[ch]=fbIn_[ch];clockOperator(ops_[mo],cm);clockOperator(ops_[co],cc);
    unsigned fb=bit(regs_[0xc0+ch],1,3);int32_t mod=fb?((int32_t(fb0_[ch])+fb1_[ch])>>(10-fb)):0;
    int32_t op1=computeVolume(ops_[mo],cm,(ops_[mo].phase>>10)+mod,am);fbIn_[ch]=int16_t(op1);
    bool add=regs_[0xc0+ch]&1;int32_t res;
    if(!add)res=computeVolume(ops_[co],cc,(ops_[co].phase>>10)+(fb1_[ch]>>1),am)>>1;
    else{res=(fb1_[ch]>>1)+(computeVolume(ops_[co],cc,ops_[co].phase>>10,am)>>1);res=clamp32(res,-32768,32767);}
    return res;
}

int16_t YamahaFmCore::clock(){
    if(kind_==OPN_YM2203){
        // EG divider 3: x.2 counter advances 1, skipping state 3.
        if(bit(++envCounter_,0,2)==3)++envCounter_;
        int32_t out=0;for(unsigned ch=0;ch<3;ch++)out+=outputOpnChannel(ch);
        // CSM key source exists for only one prepare/clock cycle.
        for(unsigned i=0;i<12;i++)ops_[i].keyLive&=~uint8_t(1u<<2);
        return roundtripFp(out);
    }
    envCounter_+=4;int32_t pm=0;uint32_t am=0;clockOplLfo(pm,am);int32_t out=0;
    bool rhythm=(regs_[0xbd]&0x20)!=0;
    // Regular channels 0-5 always; 6 is bass drum path in rhythm mode.
    for(unsigned ch=0;ch<(rhythm?6u:9u);ch++)out+=outputOplChannel(ch,pm,am);
    if(rhythm){
        // Bass drum is almost channel 6 normal mode, except algorithm 1
        // ignores the modulator instead of adding it to the output, and the
        // current (not delayed) modulator sample drives the carrier.
        Cache c60=oplCache(6,0),c61=oplCache(6,1);
        const unsigned o60=kOplOps[6][0],o61=kOplOps[6][1];
        auto pmstep6=[&](Cache& c,unsigned opnum){
            const unsigned ro=kOplOff[opnum];
            if(!(regs_[0x20+ro]&0x40)) return;
            const unsigned bf=(unsigned(regs_[0xb0+6]&31)<<8)|regs_[0xa0+6];
            unsigned f=(bf&0x3ff)<<2;
            f=(f+((pm*int(bit(bf,7,3)))>>1))&0xfff;
            const unsigned block=bit(bf,10,3),mul=regs_[0x20+ro]&15;
            unsigned em=((mul&0xe)|bit(0xc2aa,mul))*2;if(!em)em=1;
            c.phaseStep=((f<<block)>>2)*em>>1;
        };
        pmstep6(c60,o60);pmstep6(c61,o61);
        fb0_[6]=fb1_[6];fb1_[6]=fbIn_[6];clockOperator(ops_[o60],c60);clockOperator(ops_[o61],c61);
        const unsigned fb=bit(regs_[0xc0+6],1,3);
        const int32_t fmod=fb?((int32_t(fb0_[6])+fb1_[6])>>(10-fb)):0;
        const int32_t bdmod=computeVolume(ops_[o60],c60,(ops_[o60].phase>>10)+fmod,am);
        fbIn_[6]=int16_t(bdmod);
        const int32_t carrierMod=(regs_[0xc0+6]&1)?0:(bdmod>>1);
        out+=computeVolume(ops_[o61],c61,(ops_[o61].phase>>10)+carrierMod,am);

        // Exact OPL percussion phase selections using channel 7/8 envelopes.
        Cache c70=oplCache(7,0),c71=oplCache(7,1),c80=oplCache(8,0),c81=oplCache(8,1);unsigned o70=kOplOps[7][0],o71=kOplOps[7][1],o80=kOplOps[8][0],o81=kOplOps[8][1];
        clockOperator(ops_[o70],c70);clockOperator(ops_[o71],c71);clockOperator(ops_[o80],c80);clockOperator(ops_[o81],c81);
        uint32_t p13=ops_[o70].phase>>10,p17=ops_[o81].phase>>10;uint32_t sel=(bit(p13,2)^bit(p13,7))|bit(p13,3)|(bit(p17,5)^bit(p17,3));uint32_t ns=bit(oplNoise_,23);
        uint32_t hhp=(sel<<9)|(0xd0>>(2*(ns^sel)));int32_t hh=computeVolume(ops_[o70],c70,hhp,am)>>1;uint32_t snp=(0x100<<bit(p13,8))^(ns<<8);int32_t sn=computeVolume(ops_[o71],c71,snp,am)>>1;out+=(hh+sn)*2;
        int32_t tom=computeVolume(ops_[o80],c80,ops_[o80].phase>>10,am)>>1;int32_t cym=computeVolume(ops_[o81],c81,0x100|(sel<<9),am)>>1;out+=(tom+cym)*2;
    }
    for(unsigned i=0;i<18;i++)ops_[i].keyLive&=~uint8_t(1u<<2);
    return roundtripFp(clamp32(out,-32768,32767));
}

} }
