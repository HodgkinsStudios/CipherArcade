#include "IremM62Audio.h"
#include "../core/Timing.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
namespace board_kungfumaster {
namespace {
enum { C=0x01,V=0x02,Z=0x04,N=0x08,I=0x10,H=0x20 };
struct AY {
 std::array<u8,16> r{}; u8 addr=0; bool active=false;
 int toneCount[3]={0,0,0}; u8 dutyCycle[3]={0,0,0},toneOut[3]={0,0,0};
 int noiseCount=0; u8 noisePrescale=0; u32 lfsr=1;
 int envCount=0; s8 envStep=0; u8 envVolume=0,envHold=0,envAlternate=0,envAttack=0,envHolding=0;
 u64 nativeAccum=0,writes=0; int current[3]={0,0,0};

 // MAME's AY8910_RESISTOR_OUTPUT model uses the measured MOSFET model with
 // a 2 kOhm load on each M62 channel.  These are the corresponding loaded
 // channel voltages, scaled by 4096 counts/volt.  Unlike the old +/- table,
 // the physical AY output is unipolar and a disabled gate selects level 0.
 static int level(int i){
  static const int v[16]={0,77,108,157,227,332,482,774,925,1492,2047,2525,3201,3934,4696,5505};
  return v[i&15];
 }
 u8 read(u8 portAInput,bool externalPortA)const{
  if(!active)return 0xff;
  static const u8 mask[16]={0xff,0x0f,0xff,0x0f,0xff,0x0f,0x1f,0xff,0x1f,0x1f,0x1f,0xff,0xff,0x0f,0xff,0xff};
  const u8 a=addr&15;if(a==14&&externalPortA)return portAInput;return r[a]&mask[a];
 }
 void address(u8 v){active=(v>>4)==0;if(active)addr=v&15;}
 void setShape(u8 shape){
  envAttack=(shape&0x04)?0x0f:0x00;
  if((shape&0x08)==0){envHold=1;envAlternate=envAttack;}else{envHold=shape&1;envAlternate=shape&2;}
  envStep=0x0f;envHolding=0;envCount=0;envVolume=u8(envStep^envAttack);
 }
 void data(u8 v){if(!active)return;r[addr&15]=v;++writes;if((addr&15)==13)setShape(v);}
 void nativeTick(){
  for(int ch=0;ch<3;++ch){
   const int period=std::max<int>(1,r[ch*2]|((r[ch*2+1]&0x0f)<<8));
   if(++toneCount[ch]>=period){
    do{toneCount[ch]-=period;dutyCycle[ch]=u8((dutyCycle[ch]-1)&0x1f);toneOut[ch]=u8(dutyCycle[ch]&1);}while(toneCount[ch]>=period);
   }
  }
  const int np=r[6]&0x1f;
  if(++noiseCount>=np){
   noiseCount=0;noisePrescale^=1;
   if(!noisePrescale){const u32 fb=((lfsr>>0)^(lfsr>>3))&1u;lfsr=(lfsr>>1)|(fb<<16);}
  }
  if(!envHolding){
   const int ep=(r[11]|(int(r[12])<<8))*2; // AY envelope advances at half the tone/noise tick rate.
   if(++envCount>=ep){
    envCount=0;--envStep;
    if(envStep<0){
     if(envHold){if(envAlternate)envAttack^=0x0f;envHolding=1;envStep=0;}
     else{if(envAlternate&&(envStep&0x10))envAttack^=0x0f;envStep&=0x0f;}
    }
   }
  }
  envVolume=u8(envStep^envAttack)&0x0f;
  const bool noise=(lfsr&1u)!=0;
  for(int ch=0;ch<3;++ch){
   const bool gate=(toneOut[ch]||((r[7]>>ch)&1)) && (noise||((r[7]>>(ch+3))&1));
   const int vi=gate?((r[8+ch]&0x10)?envVolume:(r[8+ch]&0x0f)):0;
   current[ch]=level(vi);
  }
 }
 void sample(int out[3]){
  // AY stream update cadence is chip clock/8.  The M62 feeds the AYs with
  // 3.579545 MHz / 4, so the native PSG update rate is 3,579,545 / 32 Hz.
  // Accumulate that rational rate exactly into the emulator's 192 kHz mix.
  nativeAccum+=3579545ULL;
  while(nativeAccum>=6144000ULL){nativeAccum-=6144000ULL;nativeTick();}
  out[0]=current[0];out[1]=current[1];out[2]=current[2];
 }
};

struct AnalogPercussion {
 // The M62 sound PCB drives four discrete percussion inputs from the second
 // AY-3-8910 Port A: BD, SD, OH and CH.  This keeps those real control lines
 // and models their audible envelope/noise/filter behaviour without requiring
 // MAME's transistor/op-amp netlist implementation.
 u8 lines=0; u32 noise=0x1ffffu,bdPhase=0,sdPhase=0; s32 noiseLp=0;
 u32 bdEnv=0,sdEnv=0,ohEnv=0,chEnv=0; u64 writes=0,transitions=0;
 static int tri(u32 phase){u32 q=phase>>16;return q<32768u?int(q*2u)-32768:98303-int(q*2u);}
 static void decay(u32& e,int shift){if(!e)return;u32 d=e>>shift;if(!d)d=1;e=(e>d)?e-d:0;}
 void reset(){lines=0;noise=0x1ffffu;bdPhase=sdPhase=0;noiseLp=0;bdEnv=sdEnv=ohEnv=chEnv=0;writes=transitions=0;}
 void writeLines(u8 v,bool portWrite=true){v&=0x0f;const u8 rise=u8((~lines)&v);lines=v;if(portWrite)++writes;for(u8 m=rise;m;m>>=1)transitions+=m&1;if(rise&1)bdEnv=65535;if(rise&2)sdEnv=65535;if(rise&4)ohEnv=65535;if(rise&8)chEnv=65535;}
 int sample(){
  // Deterministic wide-band source shared by snare and cymbal paths. A small
  // one-pole low-pass is subtracted to approximate the original RC high-pass.
  const u32 fb=(noise^(noise>>3))&1u;noise=(noise>>1)|(fb<<16);const int n=(noise&1)?32767:-32768;
  noiseLp+=(n-noiseLp)>>4;const int hp=n-noiseLp;
  bdPhase+=1677722u; // 75 Hz at 192 kHz
  sdPhase+=4026532u; // 180 Hz at 192 kHz
  const int bd=(int((long long)tri(bdPhase)*bdEnv>>16)*5500)>>15;
  const int sdWave=(hp*3+tri(sdPhase))/4;const int sd=(int((long long)sdWave*sdEnv>>16)*4200)>>15;
  const int oh=(int((long long)hp*ohEnv>>16)*3200)>>15;
  const int ch=(int((long long)hp*chEnv>>16)*2500)>>15;
  // Approximate capacitor discharge time constants: bass/open-hat longest,
  // snare medium, closed-hat shortest. This is intentionally a compact analog
  // model; digital CPU/port timing remains exact and deterministic.
  decay(bdEnv,15);decay(sdEnv,14);decay(ohEnv,15);decay(chEnv,13);
  return bd+sd+oh+ch;
 }
};
struct MSM {
 int signal=0,step=0;u8 data=0;bool reset=false;u64 writes=0;int prescaler=96;int bitwidth=4;
 void playmode(u8 mode){const bool s1=(mode&1)!=0,s2=(mode&2)!=0;prescaler=s1?(s2?0:48):(s2?64:96);bitwidth=(mode&4)?4:3;}
 void write(u8 v){data=(bitwidth==4)?(v&15):u8((v&7)<<1);++writes;}
 void clock(){if(reset){signal=0;step=0;return;}static const int st[49]={16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552};static const int sh[8]={-1,-1,-1,-1,2,4,6,8};int s=st[step];int d=s/8;if(data&1)d+=s/4;if(data&2)d+=s/2;if(data&4)d+=s;if(data&8)signal-=d;else signal+=d;signal=std::max(-2048,std::min(2047,signal));step=std::max(0,std::min(48,step+sh[data&7]));}
 int sample()const{return (signal&~3)*10;}
};
}
struct IremM62Audio::Impl {
 std::vector<u8> rom=std::vector<u8>(0x10000,0xff);std::array<u8,128> ram{};u8 ddr1=0,ddr2=0,p1=0,p2=0,latch=0;bool irq=false,nmi=false,wait=false;u8 a=0,b=0,cc=I;u16 x=0,sp=0,pc=0;AY ay[2];MSM msm[2];AnalogPercussion percussion;u64 aywrites=0,adwrites=0;u32 internalReadMask=0,internalWriteMask=0;u64 undefinedOpcodes=0;long long cycleDebt=0;int lastStepCycles=1;
 long double meterSum[5]={},meterSq[5]={};u64 meterN=0;
 s64 dcState=0,lp1=0,lp2=0,maxAbsRaw=0,maxAbsLp2=0;u64 clippedSamples=0,firstClipN=0,lastClipN=0;bool vckState=false,mixerPrimed=false;
 static int opcodeCycles(u8 op){
  static const u8 t[256]={
   4,2,4,4,3,3,2,2,3,3,2,2,2,2,2,2, 2,2,4,4,4,4,2,2,4,2,4,2,4,4,4,4,
   3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3, 3,3,4,4,3,3,3,3,5,5,3,10,4,10,9,12,
   2,4,4,2,2,4,2,2,2,2,2,4,2,2,4,2, 2,4,4,2,2,4,2,2,2,2,2,4,2,2,4,2,
   6,4,4,6,6,4,6,6,6,6,6,4,6,6,3,6, 6,4,4,6,6,4,6,6,6,6,6,4,6,6,3,6,
   2,2,2,4,2,2,2,2,2,2,2,2,4,6,3,3, 3,3,3,5,3,3,3,3,3,3,3,3,5,5,4,4,
   4,4,4,6,4,4,4,4,4,4,4,4,6,6,5,5, 4,4,4,6,4,4,4,4,4,4,4,4,6,6,5,5,
   2,2,2,4,2,2,2,2,2,2,2,2,3,4,3,3, 3,3,3,5,3,3,3,3,3,3,3,3,4,4,4,4,
   4,4,4,6,4,4,4,4,4,4,4,4,5,5,5,5, 4,4,4,6,4,4,4,4,4,4,4,4,5,5,5,5};
  return t[op];
 }
 u8 rd(u16 ad){if(ad<0x20)internalReadMask|=(1u<<ad);if(ad>=0x80&&ad<=0xff)return ram[ad-0x80];if(ad==0||ad==1)return 0xff;if(ad==2){u8 ext=0xff;if(p2&0x08)ext=ay[0].read(latch,true);else if(p2&0x10)ext=ay[1].read(latch,false);return (p1&ddr1)|(ext&~ddr1);}if(ad==3){u8 ext=0;return (p2&ddr2)|(ext&~ddr2);}if(ad>=0x4000)return rom[ad];return 0xff;}
 void wr(u16 ad,u8 v){if(ad<0x20)internalWriteMask|=(1u<<ad);if(ad>=0x80&&ad<=0xff){ram[ad-0x80]=v;return;}if(ad==0){ddr1=v;return;}if(ad==1){ddr2=v;return;}if(ad==2){p1=v;return;}if(ad==3){u8 old=p2;if((old&1)&&!(v&1)){if(old&4){if(old&8)ay[0].address(p1);if(old&0x10)ay[1].address(p1);}else{
   if(old&8){
    const bool accepted=ay[0].active;const u8 aa=ay[0].addr;const u8 oldEnable=ay[0].r[7];ay[0].data(p1);++aywrites;
    if(accepted){
     bool drive=false;u8 d=0xff;
     if(aa==15&&(ay[0].r[7]&0x80)){drive=true;d=ay[0].r[15];}
     else if(aa==7&&((oldEnable^ay[0].r[7])&0x80)){drive=true;d=(ay[0].r[7]&0x80)?ay[0].r[15]:0xff;}
     if(drive){msm[0].playmode((d>>2)&7);msm[1].playmode(((d>>2)&4)|3);msm[0].reset=(d&1)!=0;msm[1].reset=(d&2)!=0;}
    }
   }
   if(old&0x10){
    const bool accepted=ay[1].active;const u8 aa=ay[1].addr;const u8 oldEnable=ay[1].r[7];ay[1].data(p1);++aywrites;
    if(accepted){
     if(aa==14&&(ay[1].r[7]&0x40))percussion.writeLines(ay[1].r[14],true);
     else if(aa==7&&((oldEnable^ay[1].r[7])&0x40))percussion.writeLines((ay[1].r[7]&0x40)?ay[1].r[14]:0,false);
    }
   }
  }}p2=v;return;}u16 dec=ad&0x0803;if(dec==0x0800){if(latch&0x80)irq=false;return;}if(dec==0x0801){msm[0].write(v);++adwrites;return;}if(dec==0x0802){msm[1].write(v);++adwrites;return;}}
 u16 r16(u16 ad){return u16(rd(ad)<<8)|rd(ad+1);}void push(u8 v){wr(sp--,v);}u8 pull(){return rd(++sp);}void push16(u16 v){push(v&255);push(v>>8);}u16 pull16(){u16 h=pull();return u16(h<<8)|pull();}
 void nz(u8 v){cc=(cc&~(N|Z))|(v?0:Z)|(v&0x80?N:0);}void nz16(u16 v){cc=(cc&~(N|Z))|(v?0:Z)|(v&0x8000?N:0);}u8 add8(u8 l,u8 r,bool cy){int c=cy&&(cc&C);int z=l+r+c;cc&=~(H|N|Z|V|C);if(((l&15)+(r&15)+c)>15)cc|=H;u8 q=z; nz(q);if((~(l^r)&(l^q)&0x80))cc|=V;if(z>255)cc|=C;return q;}u8 sub8(u8 l,u8 r,bool cy){int c=cy&&(cc&C);int z=int(l)-int(r)-c;u8 q=z;cc&=~(N|Z|V|C);nz(q);if(((l^r)&(l^q)&0x80))cc|=V;if(z<0)cc|=C;return q;}
 u8 fetch(){return rd(pc++);}u16 fetch16(){u16 h=fetch();return u16(h<<8)|fetch();}u16 eaDir(){return fetch();}u16 eaIdx(){return u16(x+fetch());}u16 eaExt(){return fetch16();}
 void branch(bool take){s8 d=static_cast<s8>(fetch());if(take)pc=u16(pc+d);}void irqEnter(u16 vec,bool mask){wait=false;if(mask){push16(pc);push16(x);push(a);push(b);push(cc);cc|=I;}pc=r16(vec);}
 void reset(){ram.fill(0);ddr1=ddr2=p1=p2=latch=0;irq=nmi=wait=false;a=b=0;x=0;sp=0;cc=I;ay[0]=AY();ay[1]=AY();msm[0]=MSM();msm[1]=MSM();percussion.reset();
 // The MSM devices themselves reset to S96_4B/SEX_4B, but AY reset then
 // places Port B in input/high-impedance state. MAME propagates that as
 // 0xff to the M62 Port-B handler: both ADPCM chips are held in reset and
 // the first chip's internal VCK is stopped until the sound program enables
 // the AY output port and writes its real control value.
 msm[0].playmode(7);msm[1].playmode(7);msm[0].reset=true;msm[1].reset=true;irq=true;aywrites=adwrites=0;internalReadMask=internalWriteMask=0;undefinedOpcodes=0;cycleDebt=0;lastStepCycles=1;std::fill(meterSum,meterSum+5,0.0L);std::fill(meterSq,meterSq+5,0.0L);meterN=0;dcState=lp1=lp2=0;maxAbsRaw=maxAbsLp2=0;clippedSamples=firstClipN=lastClipN=0;vckState=false;mixerPrimed=false;pc=r16(0xfffe);}
 int unary(u8 op,u8 v,bool&write){write=true;switch(op&15){case 0:v=sub8(0,v,false);break;case 3:v=~v;cc=(cc&~(N|Z|V|C))|C;nz(v);break;case 4:{u8 c=v&1;v>>=1;cc=(cc&~(N|Z|C|V))|(c?C:0);nz(v);cc&=~N;if(((cc&N)!=0)^((cc&C)!=0))cc|=V;break;}case 6:{u8 oc=cc&C,c=v&1;v=u8((v>>1)|(oc?0x80:0));cc=(cc&~(N|Z|C|V))|(c?C:0);nz(v);if(((cc&N)!=0)^((cc&C)!=0))cc|=V;break;}case 7:{u8 c=v&1;v=u8((v>>1)|(v&0x80));cc=(cc&~(N|Z|C|V))|(c?C:0);nz(v);if(((cc&N)!=0)^((cc&C)!=0))cc|=V;break;}case 8:{u8 c=v>>7;v<<=1;cc=(cc&~(N|Z|C|V))|(c?C:0);nz(v);if(((cc&N)!=0)^((cc&C)!=0))cc|=V;break;}case 9:{u8 oc=cc&C,c=v>>7;v=u8((v<<1)|(oc?1:0));cc=(cc&~(N|Z|C|V))|(c?C:0);nz(v);if(((cc&N)!=0)^((cc&C)!=0))cc|=V;break;}case 0xa:v--;cc&=~(N|Z|V);nz(v);if(v==0x7f)cc|=V;break;case 0xc:v++;cc&=~(N|Z|V);nz(v);if(v==0x80)cc|=V;break;case 0xd:cc&=~(N|Z|V|C);nz(v);write=false;break;case 0xf:v=0;cc&=~(N|V|C);cc|=Z;break;default:write=false;break;}return v;}
 int step(){
  if(nmi){nmi=false;irqEnter(0xfffc,true);lastStepCycles=12;return 12;}if(irq&&!(cc&I)){irqEnter(0xfff8,true);lastStepCycles=12;return 12;}if(wait){lastStepCycles=1;return 1;}
  u8 op=fetch();lastStepCycles=opcodeCycles(op);
  if(op>=0x20&&op<=0x2f){bool t=false;switch(op&15){case 0:t=true;break;case 1:t=false;break;case 2:t=!(cc&(C|Z));break;case 3:t=(cc&(C|Z));break;case 4:t=!(cc&C);break;case 5:t=cc&C;break;case 6:t=!(cc&Z);break;case 7:t=cc&Z;break;case 8:t=!(cc&V);break;case 9:t=cc&V;break;case 10:t=!(cc&N);break;case 11:t=cc&N;break;case 12:t=((cc&N)!=0)==((cc&V)!=0);break;case 13:t=((cc&N)!=0)!=((cc&V)!=0);break;case 14:t=!(cc&Z)&&(((cc&N)!=0)==((cc&V)!=0));break;case 15:t=(cc&Z)||(((cc&N)!=0)!=((cc&V)!=0));break;}branch(t);return 3;}
  switch(op){case 0x01:return 2;case 0x04:{u16 d=u16(a<<8)|b;u8 c=d&1;d>>=1;a=d>>8;b=d;cc=(cc&~(N|Z|C|V))|(c?C:0);nz16(d);cc&=~N;return 3;}case 0x05:{u16 d=u16(a<<8)|b;u8 c=d>>15;d<<=1;a=d>>8;b=d;cc=(cc&~(N|Z|C|V))|(c?C:0);nz16(d);if(((cc&N)!=0)^((cc&C)!=0))cc|=V;return 3;}case 0x06:cc=a;return 2;case 0x07:a=cc;return 2;case 0x08:++x;cc=(cc&~Z)|(x?0:Z);return 3;case 0x09:--x;cc=(cc&~Z)|(x?0:Z);return 3;case 0x0a:cc&=~V;return 2;case 0x0b:cc|=V;return 2;case 0x0c:cc&=~C;return 2;case 0x0d:cc|=C;return 2;case 0x0e:cc&=~I;return 2;case 0x0f:cc|=I;return 2;case 0x10:a=sub8(a,b,false);return 2;case 0x11:(void)sub8(a,b,false);return 2;case 0x16:b=a;nz(b);cc&=~V;return 2;case 0x17:a=b;nz(a);cc&=~V;return 2;case 0x19:{int adj=0;const u8 old=a;if((old&0x0f)>9||(cc&H))adj|=0x06;if(old>0x99||(cc&C))adj|=0x60;const int sum=int(old)+adj;a=u8(sum);cc&=~(N|Z|C);nz(a);if(sum>0xff||adj>=0x60)cc|=C;return 2;}case 0x1b:a=add8(a,b,false);return 2;
  case 0x30:x=sp+1;return 3;case 0x31:++sp;return 3;case 0x32:a=pull();return 4;case 0x33:b=pull();return 4;case 0x34:--sp;return 3;case 0x35:sp=x-1;return 3;case 0x36:push(a);return 4;case 0x37:push(b);return 4;case 0x38:x=pull16();return 5;case 0x39:pc=pull16();return 5;case 0x3a:x=u16(x+b);return 3;case 0x3b:cc=pull();b=pull();a=pull();x=pull16();pc=pull16();return 10;case 0x3c:push16(x);return 5;case 0x3d:{u16 d=u16(a)*u16(b);a=d>>8;b=d;cc=(cc&~C)|((b&0x80)?C:0);return 10;}case 0x3e:wait=true;return 9;case 0x3f:irqEnter(0xfffa,true);return 12;default:break;}
  if((op&0xf0)==0x40||(op&0xf0)==0x50){u8&r=((op&0xf0)==0x40)?a:b;bool w=false;r=unary(op,r,w);return 2;}
  if((op&0xf0)==0x60||(op&0xf0)==0x70){u16 ea=((op&0xf0)==0x60)?eaIdx():eaExt();if((op&15)==0x0e){pc=ea;return (op&0xf0)==0x60?3:3;}bool w=false;u8 q=unary(op,rd(ea),w);if(w)wr(ea,q);return (op&0xf0)==0x60?6:7;}
  if(op==0x8d){s8 d=static_cast<s8>(fetch());push16(pc);pc=u16(pc+d);return 7;}
  // A/B arithmetic and load/store groups.
  int hi=op>>4,lo=op&15;if(hi>=8){int mode=hi&3;bool grpB=hi>=0xc;u16 ea=0;bool imm=mode==0;if(!imm)ea=mode==1?eaDir():mode==2?eaIdx():eaExt();auto gv=[&](){return imm?fetch():rd(ea);};auto gv16=[&](){return imm?fetch16():r16(ea);};u8&rr=grpB?b:a;
   if(!grpB&&lo==3){u16 lhs=u16(a<<8)|b,rhs=gv16();int z=int(lhs)-int(rhs);u16 q=z;cc&=~(N|Z|V|C);nz16(q);if(((lhs^rhs)&(lhs^q)&0x8000))cc|=V;if(z<0)cc|=C;a=q>>8;b=q;return imm?4:6;}
   if(grpB&&lo==3){u16 lhs=u16(a<<8)|b,rhs=gv16();u32 z=lhs+rhs;u16 q=z;cc&=~(N|Z|V|C);nz16(q);if((~(lhs^rhs)&(lhs^q)&0x8000))cc|=V;if(z>0xffff)cc|=C;a=q>>8;b=q;return imm?4:6;}
   if(!grpB&&lo==0){rr=sub8(rr,gv(),false);return 3;}if(!grpB&&lo==1){(void)sub8(rr,gv(),false);return 3;}if(!grpB&&lo==2){rr=sub8(rr,gv(),true);return 3;}
   if(grpB&&lo==0){rr=sub8(rr,gv(),false);return 3;}if(grpB&&lo==1){(void)sub8(rr,gv(),false);return 3;}if(grpB&&lo==2){rr=sub8(rr,gv(),true);return 3;}
   if(lo==4){rr&=gv();cc&=~(N|Z|V);nz(rr);return 3;}if(lo==5){u8 q=rr&gv();cc&=~(N|Z|V);nz(q);return 3;}if(lo==6){rr=gv();cc&=~(N|Z|V);nz(rr);return 3;}
   if(lo==7&&!imm){wr(ea,rr);cc&=~(N|Z|V);nz(rr);return 4;}if(lo==8){rr^=gv();cc&=~(N|Z|V);nz(rr);return 3;}if(lo==9){rr=add8(rr,gv(),true);return 3;}if(lo==0xa){rr|=gv();cc&=~(N|Z|V);nz(rr);return 3;}if(lo==0xb){rr=add8(rr,gv(),false);return 3;}
   if(!grpB&&lo==0xc){u16 q=gv16();int z=int(x)-int(q);u16 r=z;cc&=~(N|Z|V|C);nz16(r);if(((x^q)&(x^r)&0x8000))cc|=V;if(z<0)cc|=C;return 5;}
   if(!grpB&&lo==0xd&&!imm){push16(pc);pc=ea;return 7;}
   if(!grpB&&lo==0xe){sp=gv16();cc&=~(N|Z|V);nz16(sp);return 4;}if(!grpB&&lo==0xf&&!imm){wr(ea,sp>>8);wr(ea+1,sp);cc&=~(N|Z|V);nz16(sp);return 5;}
   if(grpB&&lo==0xc){u16 q=gv16();a=q>>8;b=q;cc&=~(N|Z|V);nz16(q);return 4;}if(grpB&&lo==0xd&&!imm){u16 q=u16(a<<8)|b;wr(ea,q>>8);wr(ea+1,q);cc&=~(N|Z|V);nz16(q);return 5;}if(grpB&&lo==0xe){x=gv16();cc&=~(N|Z|V);nz16(x);return 4;}if(grpB&&lo==0xf&&!imm){wr(ea,x>>8);wr(ea+1,x);cc&=~(N|Z|V);nz16(x);return 5;}
  }
  ++undefinedOpcodes;
  return 2; // Undefined opcode: preserve forward progress for diagnostics.
 }
 int mix(){
  int a0[3],a1[3];ay[0].sample(a0);ay[1].sample(a1);
  const int ay0=a0[0]+a0[1]+a0[2],ay1=a1[0]+a1[1]+a1[2];
  const int c[5]={ay0,ay1,msm[0].sample(),msm[1].sample(),percussion.sample()};
  s64 raw=0;for(int i=0;i<5;++i){raw+=c[i];meterSum[i]+=c[i];meterSq[i]+=static_cast<long double>(c[i])*c[i];}++meterN;maxAbsRaw=std::max(maxAbsRaw, raw<0?-raw:raw);
  // The real M62 routes all six AY resistor outputs and both MSM outputs
  // through an analog netlist.  Keep the same source-domain scaling, then
  // approximate the board's AC coupling and bandwidth with deterministic
  // integer filters.  The 1/2048 DC servo is ~15 Hz at 192 kHz; the two
  // half-step low-pass sections gently roll off ultrasonic square/noise
  // content before the host anti-alias FIR without changing chip timing.
  if(!mixerPrimed){dcState=raw;lp1=lp2=0;mixerPrimed=true;}
  dcState+=(raw-dcState)>>11;
  const s64 hp=raw-dcState;
  lp1+=(hp-lp1)>>1;
  lp2+=(lp1-lp2)>>1;
  maxAbsLp2=std::max(maxAbsLp2, lp2<0?-lp2:lp2);
  s64 v=(lp2*3)/2; // calibrated compact output-stage gain
  if(v>32767||v<-32768){++clippedSamples;if(firstClipN==0)firstClipN=meterN;lastClipN=meterN;v=std::max<s64>(-32768,std::min<s64>(32767,v));}
  return static_cast<int>(v);
 }
 double componentAcRms(int i)const{if(i<0||i>=5||!meterN)return 0.0;long double m=meterSum[i]/meterN;long double q=meterSq[i]/meterN-m*m;return std::sqrt(static_cast<double>(q>0?q:0));}
 u64 clipCount()const{return clippedSamples;} s64 rawPeak()const{return maxAbsRaw;} s64 lpPeak()const{return maxAbsLp2;} u64 firstClip()const{return firstClipN;} u64 lastClip()const{return lastClipN;}
};
IremM62Audio::IremM62Audio():impl_(new Impl),samples_generated_(0),base_index_(0),command_writes_(0),sample_main_remainder_(0),vck_main_remainder_(0),sound_ratio_accum_(0){reset();}
IremM62Audio::~IremM62Audio(){delete impl_;}
void IremM62Audio::setSoundROM(const std::vector<u8>&r){impl_->rom=r;if(impl_->rom.size()<0x10000)impl_->rom.resize(0x10000,0xff);impl_->reset();}
void IremM62Audio::reset(){samples_.clear();samples_generated_=base_index_=command_writes_=0;sample_main_remainder_=vck_main_remainder_=0;sound_ratio_accum_=0;impl_->reset();}
void IremM62Audio::commandWrite(u8 v){impl_->latch=v;++command_writes_;if((v&0x80)==0)impl_->irq=true;}
u8 IremM62Audio::soundLatch()const{return impl_->latch;}
void IremM62Audio::tick(int mc){if(mc<=0)return;
 sound_ratio_accum_+=u64(mc)*3579545ULL;u64 sc=sound_ratio_accum_/12288000ULL;sound_ratio_accum_%=12288000ULL;impl_->cycleDebt+=static_cast<long long>(sc);while(impl_->cycleDebt>0){impl_->step();impl_->cycleDebt-=impl_->lastStepCycles;}
 const int prescaler=impl_->msm[0].prescaler;
 if(prescaler>0){
  // MSM5205 VCK is a square wave. MAME drives the 6803 NMI from VCK and
  // captures ADPCM data on the MSM5205 falling edge. Model both half-cycles
  // instead of collapsing capture+NMI onto one instant.
  const u32 vckHalfMain=static_cast<u32>(prescaler*4);
  vck_main_remainder_+=static_cast<u32>(mc);
  while(vck_main_remainder_>=vckHalfMain){
   vck_main_remainder_-=vckHalfMain;impl_->vckState=!impl_->vckState;
   if(impl_->vckState)impl_->nmi=true;
   else{impl_->msm[0].clock();impl_->msm[1].clock();}
  }
 }else{vck_main_remainder_=0;impl_->vckState=false;}
 sample_main_remainder_+=static_cast<u32>(mc);while(sample_main_remainder_>=16){sample_main_remainder_-=16;samples_.push_back(static_cast<s16>(impl_->mix()));++samples_generated_;}
 if(samples_.size()>384000){
  // Compact in large chunks.  The previous half-second sliding window erased
  // a handful of samples after virtually every CPU instruction, repeatedly
  // memmoving ~96k samples.  Retaining 1-2 seconds and erasing 192k at once
  // is semantically identical for the frontend cursor and vastly cheaper.
  const std::size_t n=192000;
  base_index_+=n;
  samples_.erase(samples_.begin(),samples_.begin()+static_cast<std::ptrdiff_t>(n));
 }}
void IremM62Audio::copySamplesSince(u64 ai,std::vector<s16>&out,u64&next)const{u64 st=std::max(ai,base_index_),end=base_index_+samples_.size();if(st>end)st=end;out.assign(samples_.begin()+static_cast<std::ptrdiff_t>(st-base_index_),samples_.end());next=end;}
u64 IremM62Audio::ayWrites()const{return impl_->aywrites;}u64 IremM62Audio::adpcmWrites()const{return impl_->adwrites;}u16 IremM62Audio::soundPC()const{return impl_->pc;}
u64 IremM62Audio::percussionWrites()const{return impl_->percussion.writes;}u64 IremM62Audio::percussionTransitions()const{return impl_->percussion.transitions;}
double IremM62Audio::componentAcRms(int i)const{return impl_->componentAcRms(i);}
u64 IremM62Audio::clippedSamples()const{return impl_->clipCount();}
s64 IremM62Audio::mixerRawPeak()const{return impl_->rawPeak();}
s64 IremM62Audio::mixerFilteredPeak()const{return impl_->lpPeak();}
u64 IremM62Audio::firstClipSample()const{return impl_->firstClip();}
u64 IremM62Audio::lastClipSample()const{return impl_->lastClip();}
u32 IremM62Audio::soundInternalReadMask()const{return impl_->internalReadMask;}u32 IremM62Audio::soundInternalWriteMask()const{return impl_->internalWriteMask;}u64 IremM62Audio::soundUndefinedOpcodes()const{return impl_->undefinedOpcodes;}
}
