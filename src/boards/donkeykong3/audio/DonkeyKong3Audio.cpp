// Created by Jacob Hodgkins
#include "DonkeyKong3Audio.h"
#include <cmath>
#include <algorithm>
namespace board_donkeykong3 { namespace {
const int LEN[32]={10,254,20,2,40,4,80,6,160,8,60,10,14,12,26,14,12,16,24,18,48,20,96,22,192,24,72,26,16,28,32,30};
const int NP[16]={2,4,8,16,32,48,64,80,101,127,190,254,381,508,1017,2034};
const u8 DUTY[4][8]={{0,0,0,0,0,0,0,1},{0,0,0,0,0,0,1,1},{0,0,0,0,1,1,1,1},{1,1,1,1,1,1,0,0}};
struct MixLut {
 std::array<float,31> pulse; std::array<float,16*16*128> tnd;
 MixLut(){
  for(int p=0;p<31;p++) pulse[p]=p?float(95.88/(8128.0/p+100.0)):0.0f;
  for(int t=0;t<16;t++)for(int n=0;n<16;n++)for(int d=0;d<128;d++){double x=t/8227.0+n/12241.0+d/22638.0;tnd[(t*16+n)*128+d]=x?float(159.79/(1.0/x+100.0)):0.0f;}
 }
};
const MixLut& mixLut(){static const MixLut l;return l;}
}
DonkeyKong3Audio::Apu::Apu(){p1.ch1=true;reset();}
void DonkeyKong3Audio::Apu::Pulse::control(u8 v){duty=(v>>6)&3;env.write(v);}
void DonkeyKong3Audio::Apu::Pulse::sweep(u8 v){swEnable=v&0x80;swPeriod=((v>>4)&7)+1;swNeg=v&8;swShift=v&7;swReload=true;}
void DonkeyKong3Audio::Apu::Pulse::low(u8 v){period=(period&0x700)|v;}
void DonkeyKong3Audio::Apu::Pulse::high(u8 v){period=(period&0xff)|((v&7)<<8);if(enabled)length=LEN[(v>>3)&31];seq=0;env.start=true;}
int DonkeyKong3Audio::Apu::Pulse::target()const{int d=period>>swShift;return swNeg?period-d-(ch1?1:0):period+d;}
void DonkeyKong3Audio::Apu::Pulse::tick(){if(timer==0){timer=period;seq=(seq+7)&7;}else timer--;}
void DonkeyKong3Audio::Apu::Pulse::half(){
 if(!env.loop&&length)length--;
 --swDiv;
 if(swDiv==0){if(swEnable&&swShift&&period>=8&&target()<=0x7ff)period=target();swDiv=swPeriod;}
 if(swReload){swReload=false;swDiv=swPeriod;}
}
int DonkeyKong3Audio::Apu::Pulse::out()const{return(!enabled||!length||period<8||(!swNeg&&target()>0x7ff)||DUTY[duty][seq]==0)?0:env.out();}
void DonkeyKong3Audio::Apu::Triangle::tick(){if(timer==0){timer=period;if(length&&linear)seq=(seq+1)&31;}else timer--;}int DonkeyKong3Audio::Apu::Triangle::out()const{static const int W[32]={15,14,13,12,11,10,9,8,7,6,5,4,3,2,1,0,0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15};return W[seq];}
void DonkeyKong3Audio::Apu::Noise::tick(){if(timer==0){timer=period-1;/* DK3 uses the original RP2A03: its noise LFSR ignores the later short-mode tap. */int fb=(shift^(shift>>1))&1;shift=u16((shift>>1)|(fb<<14));}else timer--;}int DonkeyKong3Audio::Apu::Noise::out()const{return(!enabled||!length||(shift&1))?0:env.out();}
void DonkeyKong3Audio::Apu::reset(){p1=Pulse();p1.ch1=true;p2=Pulse();p2.ch1=false;tri=Triangle();noise=Noise();dac=0;frame=0;odd=false;fiveStep=false;irqInhibit=false;frameWriteDelay=0;pendingFrameValue=-1;cpuCycles=0;}
void DonkeyKong3Audio::Apu::write(u16 a,u8 v){switch(a){case 0x4000:p1.control(v);break;case 0x4001:p1.sweep(v);break;case 0x4002:p1.low(v);break;case 0x4003:p1.high(v);break;case 0x4004:p2.control(v);break;case 0x4005:p2.sweep(v);break;case 0x4006:p2.low(v);break;case 0x4007:p2.high(v);break;case 0x4008:tri.control=v&0x80;tri.reload=v&0x7f;break;case 0x400a:tri.period=(tri.period&0x700)|v;break;case 0x400b:tri.period=(tri.period&0xff)|((v&7)<<8);if(tri.enabled)tri.length=LEN[(v>>3)&31];tri.reloadFlag=true;break;case 0x400c:noise.env.write(v);break;case 0x400e:noise.mode=v&0x80;noise.period=NP[v&15];break;case 0x400f:if(noise.enabled)noise.length=LEN[(v>>3)&31];noise.env.start=true;break;case 0x4011:dac=v&0x7f;break;case 0x4015:p1.enabled=v&1;if(!p1.enabled)p1.length=0;p2.enabled=v&2;if(!p2.enabled)p2.length=0;tri.enabled=v&4;if(!tri.enabled)tri.length=0;noise.enabled=v&8;if(!noise.enabled)noise.length=0;break;case 0x4017:pendingFrameValue=v;frameWriteDelay=(cpuCycles&1)?4:3;irqInhibit=(v&0x40)!=0;break;}}
void DonkeyKong3Audio::Apu::applyFrameWrite(u8 v){fiveStep=(v&0x80)!=0;irqInhibit=(v&0x40)!=0;frame=0;if(fiveStep){quarter();half();}}
u8 DonkeyKong3Audio::Apu::status()const{return (p1.length?1:0)|(p2.length?2:0)|(tri.length?4:0)|(noise.length?8:0);}
void DonkeyKong3Audio::Apu::quarter(){p1.env.quarter();p2.env.quarter();noise.env.quarter();if(tri.reloadFlag)tri.linear=tri.reload;else if(tri.linear)tri.linear--;if(!tri.control)tri.reloadFlag=false;}
void DonkeyKong3Audio::Apu::half(){p1.half();p2.half();if(!tri.control&&tri.length)tri.length--;if(!noise.env.loop&&noise.length)noise.length--;}
void DonkeyKong3Audio::Apu::clock(){
 ++cpuCycles; odd=!odd; tri.tick(); if(!odd){p1.tick();p2.tick();noise.tick();}
 ++frame;
 if(fiveStep){if(frame==7457||frame==22371)quarter();else if(frame==14913||frame==37281){quarter();half();}if(frame>=37282)frame=0;}
 else{if(frame==7457||frame==22371)quarter();else if(frame==14913||frame==29829){quarter();half();}if(frame>=29830)frame=0;}
 if(frameWriteDelay>0&&--frameWriteDelay==0&&pendingFrameValue>=0){const u8 v=u8(pendingFrameValue);pendingFrameValue=-1;applyFrameWrite(v);}
}
float DonkeyKong3Audio::Apu::output()const{const int p=p1.out()+p2.out(),t=tri.out(),n=noise.out();const MixLut& l=mixLut();return l.pulse[p]+l.tnd[(t*16+n)*128+dac];}
DonkeyKong3Audio::Chip::Chip(){cpu.connect(this);ram.fill(0);apuWrites.fill(0);}
u8 DonkeyKong3Audio::Chip::cpuRead(u16 a){if(a==0x4015)return apu.status();if(a==0x4016)return owner?owner->latches_[index?2:0]:0;if(a==0x4017)return index?0xff:(owner?owner->latches_[1]:0);if(a<0x8000)return ram[a&0x7ff];return rom?(*rom)[a&0x1fff]:0xff;}
void DonkeyKong3Audio::Chip::cpuWrite(u16 a,u8 v){
 if(a<0x8000)ram[a&0x7ff]=v;
 if(a>=0x4000&&a<=0x4017){pendingApuWrite=true;pendingApuAddr=a;pendingApuValue=v;}
}
void DonkeyKong3Audio::Chip::powerOn(){ram.fill(0);apu.reset();cpu.powerOn();resetHeld=true;instrRemain=0;pendingApuWrite=false;activeClocks=0;apuWrites.fill(0);}
void DonkeyKong3Audio::Chip::releaseReset(){if(!resetHeld)return;resetHeld=false;cpu.reset();instrRemain=7;pendingApuWrite=false;}
void DonkeyKong3Audio::Chip::assertReset(){if(resetHeld)return;resetHeld=true;apu.reset();instrRemain=0;pendingApuWrite=false;}
void DonkeyKong3Audio::Chip::commitApuWrite(){if(!pendingApuWrite)return;pendingApuWrite=false;if(pendingApuAddr>=0x4000&&pendingApuAddr<=0x4017){apuWrites[pendingApuAddr-0x4000]++;apu.write(pendingApuAddr,pendingApuValue);}}
void DonkeyKong3Audio::Chip::clock(){
 apu.clock(); if(resetHeld)return; ++activeClocks;
 if(instrRemain>0){--instrRemain;if(instrRemain==0)commitApuWrite();return;}
 instrRemain=std::max(1,cpu.step()); --instrRemain; if(instrRemain==0)commitApuWrite();
}
DonkeyKong3Audio::DonkeyKong3Audio():rom_(0),sound_phase_(0),sample_phase_(0),total_samples_(0),ring_(1<<17,0),ringWrite_(0),ringCount_(0),audio_hash_(1469598103934665603ULL),audio_peak_(0){latches_.fill(0);for(int i=0;i<2;i++){chips_[i].owner=this;chips_[i].index=i;}powerOnReset();}
void DonkeyKong3Audio::installRom(const EmbeddedDonkeyKong3RomSet*r){rom_=r;chips_[0].rom=r?&r->sound1:0;chips_[1].rom=r?&r->sound2:0;powerOnReset();}
void DonkeyKong3Audio::powerOnReset(){latches_.fill(0);sound_phase_=sample_phase_=total_samples_=0;ringWrite_=ringCount_=0;audio_hash_=1469598103934665603ULL;audio_peak_=0;for(int i=0;i<2;i++)chips_[i].powerOn();}
void DonkeyKong3Audio::reset(){for(int i=0;i<2;i++){chips_[i].assertReset();chips_[i].releaseReset();}}
void DonkeyKong3Audio::setLatch(int n,u8 v){if(n>=0&&n<3)latches_[n]=v;}
void DonkeyKong3Audio::setResetLine(bool released){for(int i=0;i<2;i++){if(released)chips_[i].releaseReset();else chips_[i].assertReset();}}
void DonkeyKong3Audio::requestVblankNmi(){for(int i=0;i<2;i++)if(!chips_[i].resetHeld)chips_[i].cpu.requestNmi();}
void DonkeyKong3Audio::advanceMainCpuClocks(int clocks){if(clocks<=0)return;u64 total=sound_phase_+u64(clocks)*315ULL;u64 sc=total/704ULL;sound_phase_=total%704ULL;for(u64 i=0;i<sc;i++){chips_[0].clock();chips_[1].clock();sample_phase_+=1408ULL;while(sample_phase_>=13125ULL){sample_phase_-=13125ULL;emitSample();}}}
void DonkeyKong3Audio::emitSample(){float v=0.5f*chips_[0].apu.output()+0.5f*chips_[1].apu.output();int s=int(v*30000.0f+(v>=0?.5f:-.5f));s=std::max(-32768,std::min(32767,s));ring_[ringWrite_]=s16(s);ringWrite_=(ringWrite_+1)%ring_.size();if(ringCount_<ring_.size())ringCount_++;total_samples_++;audio_peak_=std::max(audio_peak_,std::abs(s));u16 u=u16(s);audio_hash_^=u&255;audio_hash_*=1099511628211ULL;audio_hash_^=u>>8;audio_hash_*=1099511628211ULL;}
void DonkeyKong3Audio::copySamplesSince(u64 cursor,std::vector<s16>&out,u64&next)const{next=total_samples_;out.clear();if(cursor>=total_samples_)return;u64 available=total_samples_-cursor;if(available>ringCount_){cursor=total_samples_-ringCount_;available=ringCount_;}out.reserve((size_t)available);size_t oldest=(ringWrite_+ring_.size()-ringCount_)%ring_.size();size_t skip=(size_t)(cursor-(total_samples_-ringCount_));for(size_t i=skip;i<ringCount_;i++)out.push_back(ring_[(oldest+i)%ring_.size()]);}
u16 DonkeyKong3Audio::soundCpu1PC()const{return chips_[0].cpu.pc();}u16 DonkeyKong3Audio::soundCpu2PC()const{return chips_[1].cpu.pc();}
u64 DonkeyKong3Audio::soundCpu1Cycles()const{return chips_[0].activeClocks;}u64 DonkeyKong3Audio::soundCpu2Cycles()const{return chips_[1].activeClocks;}
u64 DonkeyKong3Audio::unsupportedOpcodes()const{return chips_[0].cpu.unsupportedOpcodes()+chips_[1].cpu.unsupportedOpcodes();}
u64 DonkeyKong3Audio::apuWriteCount(int chip,u16 address)const{if(chip<0||chip>1||address<0x4000||address>0x4017)return 0;return chips_[chip].apuWrites[address-0x4000];}
const std::array<u64,256>& DonkeyKong3Audio::sound1OpcodeCounts()const{return chips_[0].cpu.opcodeCounts();}const std::array<u64,256>& DonkeyKong3Audio::sound2OpcodeCounts()const{return chips_[1].cpu.opcodeCounts();}
}
