#pragma once
#include "../cpu/Z80Bus.h"
#include <array>

namespace board_scramble {
class ScrambleInput; class ScrambleAudio; class Z80;

class MainBus : public Z80Bus {
public:
    MainBus();
    void connect(ScrambleInput* in,ScrambleAudio* au,Z80* soundCpu);
    void setROM(const std::array<u8,0x4000>& rom){rom_=rom;}
    void reset(bool clearRam);
    u8 read8(u16 a) override; void write8(u16 a,u8 v) override;
    u8 ioRead(u16) override { return 0xff; } void ioWrite(u16,u8) override {}
    const std::array<u8,0x400>& videoRam()const{return video_;}
    const std::array<u8,0x40>& attributes()const{return attr_;}
    const std::array<u8,0x20>& spriteRam()const{return sprites_;}
    const std::array<u8,0x20>& bulletRam()const{return bullets_;}
    bool nmiEnabled()const{return nmiEnable_;} bool flipX()const{return flipX_;} bool flipY()const{return flipY_;}
    bool starsEnabled()const{return starsEnable_;}
    bool backgroundEnabled()const{return backgroundEnable_;}
    u8 soundLatch()const{return soundLatch_;}
    bool consumeWatchdogKick(){const bool v=watchdogKicked_;watchdogKicked_=false;return v;}
private:
    struct Ppi8255 {
        u8 control;
        u8 output[3],input[3];
        bool ibf[2],obf[2],inte[2],inte1,inte2,intr[2];
        Ppi8255();
    };
    static int groupMode(const Ppi8255& p,int group);
    static bool portInput(const Ppi8255& p,int port);
    static bool pcLowerInput(const Ppi8255& p){return (p.control&0x01)!=0;}
    static bool pcUpperInput(const Ppi8255& p){return (p.control&0x08)!=0;}
    void checkInterrupt(Ppi8255& p,int port);
    void setIbf(Ppi8255& p,int port,bool state);
    void setObf(Ppi8255& p,int port,bool state);
    void setInte(Ppi8255& p,int port,bool state);
    void ppiSetMode(Ppi8255& p,bool second,u8 data);
    void ppiSetPcBit(Ppi8255& p,bool second,int bit,bool state);
    u8 ppiOutputPcValue(const Ppi8255& p) const;
    void ppiOutputPc(Ppi8255& p,bool second);
    void protectionWrite(u8 data);
    u8 ppiRead(Ppi8255& p,bool second,int port);
    void ppiWrite(Ppi8255& p,bool second,int port,u8 data);
    u8 ppiReadPc(Ppi8255& p,bool second);
    u8 externalRead(bool second,int port) const;
    void externalWrite(bool second,int port,u8 value);

    std::array<u8,0x4000> rom_; std::array<u8,0x800> ram_; std::array<u8,0x400> video_;
    std::array<u8,0x40> attr_; std::array<u8,0x20> sprites_,bullets_; std::array<u8,0x80> misc_;
    ScrambleInput* input_; ScrambleAudio* audio_; Z80* soundCpu_;
    bool nmiEnable_,flipX_,flipY_,starsEnable_,backgroundEnable_,watchdogKicked_;
    u8 soundLatch_,lastSoundControl_,protectionResult_;
    u16 protectionState_;
    Ppi8255 ppi0_,ppi1_;
};

class SoundBus : public Z80Bus {
public:
    SoundBus();
    void connect(ScrambleAudio* au,Z80* cpu,const MainBus* main);
    void setROM(const std::array<u8,0x3000>& r){rom_=r;}
    void reset(bool clearRam);
    u8 read8(u16 a) override; void write8(u16 a,u8 v) override;
    u8 ioRead(u16 p) override; void ioWrite(u16 p,u8 v) override;
    u8 interruptAcknowledge(u8) override;
private:
    std::array<u8,0x3000> rom_; std::array<u8,0x400> ram_; ScrambleAudio* audio_; Z80* cpu_; const MainBus* main_;
};
} // namespace board_scramble
