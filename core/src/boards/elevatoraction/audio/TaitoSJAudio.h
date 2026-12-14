// Created by Jacob Hodgkins
#pragma once
#include "../core/Types.h"
#include <array>
#include <functional>
#include <vector>
#include <deque>
namespace board_elevatoraction {
class TaitoSJAudio {
public:
    TaitoSJAudio();
    void reset();
    // Reset the four AY/DAC devices without rewinding board time or clearing
    // the external sound-command latch. Used by watchdog soft reset.
    void softResetDevices();
    void setDipReaders(const std::function<u8()>& a,const std::function<u8()>& b){dipA_=a;dipB_=b;}
    void setNmiCallback(const std::function<void()>& cb){nmi_=cb;}
    void setMasterEnabled(bool enabled){master_enabled_=enabled;}
    bool masterEnabled() const{return master_enabled_;}
    void mainAyAddress(u8 v); void mainAyData(u8 v); u8 mainAyRead();
    void soundAyAddress(int chip,u8 v); void soundAyData(int chip,u8 v); u8 soundAyRead(int chip);
    void writeCommand(u8 v); u8 readCommand(); void clearCommandBit7();
    void writeSemaphore2(u8 v); u8 flags() const; void clearSemaphore2();
    u8 inputStatusNibble() const{return input_status_&0x0f;}
    void tickMainCycles(int cycles);
    // Advance the PSG source clock from sound-Z80 time. The 3 MHz audio CPU
    // has an exact 16:1 T-state to 187.5 kHz AY stream relationship.
    void tickSoundCycles(int cycles);
    void copySamplesSince(u64 absoluteIndex,std::vector<s16>& out,u64& nextIndex) const;
    u64 samplesGenerated() const{return samples_generated_;}
private:
    struct AY {
        std::array<u8,16> r; u8 addr; bool active;
        // Native AY stream state.  One sample is one master-clock/8 tick.
        u32 toneCount[3];
        u8 toneDuty[3],toneOutput[3];
        u32 noise;
        int noiseCount; bool noisePrescale;
        int envCount,envLevel,envStep;
        u8 envAttack;
        bool envHold,envAlternate,envHolding;
    };
    void resetAyDevices(bool cold);
    void writeReg(int chip,u8 reg,u8 v);
    u8 readReg(int chip,u8 reg);
    void restartEnvelope(AY& a);
    void advanceEnvelope(AY& a);
    void updateNmiLine();
    s16 sample();
    static int amp(u8 v);
    static int singleAmp(u8 v);
    static int tiedAmp(u8 a,u8 b,u8 c,u8 envelopeMask);
    static double dacVolume(u8 raw);
    std::array<AY,4> ay_;
    std::function<u8()> dipA_,dipB_; std::function<void()> nmi_;
    u8 command_; bool command_pending_,sem2_,nmi_enable_,nmi_line_,master_enabled_;
    u8 input_status_,dac_,dac_vol_;
    u64 sample_accum_,samples_generated_,base_; std::deque<s16> ring_;
};
}
