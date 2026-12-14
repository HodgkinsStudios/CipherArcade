// Created by Jacob Hodgkins
#pragma once
#include "../core/Types.h"
#include <array>
#include <cstddef>
#include <vector>

namespace board_millipede {

// Atari C012294 POKEY subset used by Millipede.
//
// The audio counters, polynomial generators, linking, high-clock modes and
// high-pass filters are advanced one 1.512 MHz board clock at a time.  The
// keyboard/serial pins are not connected by the Millipede PCB, so those
// external interfaces are intentionally represented only by their idle status
// registers.
class Pokey {
public:
    Pokey();
    void reset();

    // Millipede wires each POKEY's ALLPOT input to one 8-switch DIP bank.
    void setAllPot(u8 v) { external_allpot_=v; }

    u8 read(u8 reg);
    void write(u8 reg,u8 data);

    // Advance one physical POKEY input clock (same 1.512 MHz source as CPU).
    void tickOne();

    // Legacy-linear POKEY level, already scaled for Millipede's 0.50 route.
    s32 sample192k() const;

private:
    enum : u8 {
        AUDC_NOTPOLY5=0x80, AUDC_POLY4=0x40, AUDC_PURE=0x20,
        AUDC_VOLONLY=0x10, AUDC_VOLUME_MASK=0x0f,
        AUDCTL_POLY9=0x80, AUDCTL_CH1_HICLK=0x40,
        AUDCTL_CH3_HICLK=0x20, AUDCTL_CH12_JOINED=0x10,
        AUDCTL_CH34_JOINED=0x08, AUDCTL_CH1_FILTER=0x04,
        AUDCTL_CH2_FILTER=0x02, AUDCTL_CLK_15KHZ=0x01,
        IRQ_TIMR1=0x01, IRQ_TIMR2=0x02, IRQ_TIMR4=0x04, IRQ_SEROC=0x08,
        SK_RESET=0x03
    };

    struct Channel {
        u8 audf=0;
        u8 audc=0xb0;
        int counter=0;
        int borrow=0;
        u8 output=0;
        u8 filter_sample=0;
    };

    static const std::array<u32,15>& poly4Table();
    static const std::array<u32,31>& poly5Table();
    static const std::array<u32,511>& poly9Table();
    static const std::vector<u32>& poly17Table();

    void resetChannel(int ch);
    void incChannel(int ch,int borrowCycles);
    bool checkBorrow(int ch);
    void processChannel(int ch);
    void stimer();
    void resetSerialState();

    std::array<Channel,4> ch_;
    u8 audctl_;
    u8 external_allpot_;
    u8 internal_allpot_;
    u8 kbcode_;
    u8 serin_;
    u8 irqst_;
    u8 irqen_;
    u8 skstat_;
    u8 skctl_;
    int clock28_;
    int clock114_;
    u32 p4_,p5_,p9_,p17_;
};

} // namespace board_millipede
