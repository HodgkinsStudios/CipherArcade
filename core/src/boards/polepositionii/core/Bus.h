#pragma once
#include "Types.h"
#include "../cpu/Z80Bus.h"
#include "../cpu/Z8002.h"
#include <array>

namespace board_polepositionii {
class PolePositionVideo;
class PolePositionAudio;
class PolePositionInput;
class Z80;
class Namco51xx;
class Namco52xx;
class Namco53xx;
class Namco54xx;

class PolePositionBus;

class PolePositionSubBus : public Z8002Bus {
public:
    PolePositionSubBus();
    void attach(PolePositionBus* board, int which);
    u8 read8(u16 address) override;
    void write8(u16 address, u8 value) override;
    u16 read16(u16 address) override;
    void write16(u16 address, u16 value) override;
private:
    PolePositionBus* board_;
    int which_;
};

class PolePositionBus : public Z80Bus {
public:
    PolePositionBus();
    void connect(PolePositionVideo* video, PolePositionAudio* audio, PolePositionInput* input, Z80* z80);
    void connectCustom(Namco51xx* n51, Namco52xx* n52, Namco53xx* n53, Namco54xx* n54);
    void io06ClockEdge(bool falling);
    void reset();
    void tick(int cpuCycles);
    bool watchdogVblank();
    void installROM(const std::array<u8,0x3000>* mainrom,
                    const std::array<u8,0x8000>* sub1rom,
                    const std::array<u8,0x8000>* sub2rom);

    u8 read8(u16 address) override;
    void write8(u16 address, u8 value) override;
    u8 ioRead(u16 port) override;
    void ioWrite(u16 port, u8 value) override;

    PolePositionSubBus& subBus(int n) { return subbus_[n & 1]; }
    void setScanline(int s) { scanline_ = s; }
    int scanline() const { return scanline_; }
    bool mainIrqEnabled() const { return latch_[0]; }
    bool subRunning(int n) const { return latch_[4 + (n & 1)]; }
    // Each Z8002 has its own NVI-enable register. The current reference
    // driver annotates these addresses as explicitly non-shared; a zero write
    // also clears the NVI input line of the CPU that performed the write.
    bool subNviEnabled(int n) const { return sub_nvi_enable_[n & 1]; }
    bool takeSubNviClearRequest(int n) {
        const int which = n & 1;
        const bool pending = sub_nvi_clear_pending_[which];
        sub_nvi_clear_pending_[which] = false;
        return pending;
    }
    bool autoStart() const { return !latch_[6]; }
    u8 io06Control() const { return io06_control_; }
    const std::array<u64,4>& io06DataWrites() const { return io06_data_writes_; }
    const std::array<u64,4>& io06DataReads() const { return io06_data_reads_; }
    u64 io06ControlWrites() const { return io06_control_writes_; }

    const std::array<u8,0x800>& nvram() const { return nvram_; }
    std::array<u8,0x800>& nvram() { return nvram_; }
    const std::array<u16,0x800>& spriteRAM() const { return sprite_; }
    const std::array<u16,0x400>& roadRAM() const { return road_; }
    const std::array<u16,0x400>& alphaRAM() const { return alpha_; }
    const std::array<u16,0x800>& viewRAM() const { return view_; }

private:
    friend class PolePositionSubBus;
    u8 subRead8(int which, u16 a) const;
    void subWrite8(int which, u16 a, u8 v);
    u16 subRead16(int which, u16 a) const;
    void subWrite16(int which, u16 a, u16 v);
    void latchWrite(int index, bool value);
    void subNviEnableWrite(int which, bool value);
    u8 readyRead() const;
    u8 io06Read();
    void io06Write(u8 value);
    void control06Write(u8 value);
    u8 read51();
    void write51(u8 value);
    u8 read53();
    u16 polePositionIIProtectionRead(u16 address) const;
    void resetCustomIOState();
    static void mergeByte(u16& word, u16 address, u8 value);

    PolePositionVideo* video_;
    PolePositionAudio* audio_;
    PolePositionInput* input_;
    Z80* z80_;
    Namco51xx* namco51_;
    Namco52xx* namco52_;
    Namco53xx* namco53_;
    Namco54xx* namco54_;
    const std::array<u8,0x3000>* mainrom_;
    const std::array<u8,0x8000>* subrom_[2];
    PolePositionSubBus subbus_[2];

    std::array<u8,0x800> nvram_;
    std::array<u8,0x400> soundram_;
    std::array<u16,0x800> sprite_;
    std::array<u16,0x400> road_;
    std::array<u16,0x400> alpha_;
    std::array<u16,0x800> view_;
    std::array<bool,8> latch_;
    bool sub_nvi_enable_[2];
    bool sub_nvi_clear_pending_[2];
    int scanline_;
    u8 adc_value_;
    bool adc_done_;
    int adc_busy_cycles_;
    int watchdog_vblanks_;
    bool custom_io_reset_;

    // 06XX interface plus legacy 51XX/53XX HLE fallback state. Normal Pole
    // Position execution uses firmware-driven 51XX/52XX/53XX/54XX devices.
    u8 io06_control_;
    std::array<u64,4> io06_data_writes_{{0,0,0,0}};
    std::array<u64,4> io06_data_reads_{{0,0,0,0}};
    u64 io06_control_writes_ = 0;
    int io51_mode_;       // 0=switch, 1=credits, 2=game
    int io51_read_phase_;
    int io51_coin_args_;
    int credits_;
    int coins_[2];
    int coins_per_credit_[2];
    int credits_per_coin_[2];
    u8 last_in0_;
    u8 last_buttons_;
    int io53_phase_;

    // Pole Position II IC25 signed x unsigned multiplier/protection state.
    // Mutable because the hardware advances its pipeline on reads.
    mutable int pp2_last_result_;
    mutable u8 pp2_last_signed_;
    mutable u8 pp2_last_unsigned_;
};
}
