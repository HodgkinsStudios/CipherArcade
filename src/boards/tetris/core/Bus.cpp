#include "Bus.h"
#include <algorithm>

namespace board_tetris {

Bus::Bus(TetrisAudio& audio, TetrisInput& input)
    : audio_(audio), input_(input), eeprom_unlocked_(false), irq_ack_(false),
      vblank_(false), watchdog_strobe_(false), coin_output_latch_(0), coin_counters_(),
      watchdog_writes_(0), coin_writes_(0), pokey_writes_(0), eeprom_writes_(0) {
    reset(true);
}

void Bus::reset(bool coldPowerOn) {
    work_ram_.fill(0);
    video_ram_.fill(0);
    palette_ram_.fill(0);
    if (coldPowerOn) eeprom_.fill(0xff);
    slapstic_.reset();
    eeprom_unlocked_ = false;
    irq_ack_ = false;
    vblank_ = false;
    watchdog_strobe_ = false;
    coin_output_latch_ = 0;
    if (coldPowerOn) coin_counters_.fill(0);
    watchdog_writes_ = 0;
    coin_writes_ = 0;
    pokey_writes_ = 0;
    eeprom_writes_ = 0;
}

bool Bus::consumeIRQAck() {
    const bool v = irq_ack_;
    irq_ack_ = false;
    return v;
}

bool Bus::consumeWatchdogStrobe() {
    const bool v = watchdog_strobe_;
    watchdog_strobe_ = false;
    return v;
}

u8 Bus::mappedRead(u16 a) {
    if (a <= 0x0fff) return work_ram_[a];
    if (a >= 0x1000 && a <= 0x1fff) return video_ram_[a - 0x1000];
    if (a >= 0x2000 && a <= 0x23ff) return palette_ram_[a & 0xff];
    if (a >= 0x2400 && a <= 0x25ff) return eeprom_[a & 0x1ff];
    if (a >= 0x2800 && a <= 0x2bff) {
        const u8 local = static_cast<u8>(a & 0x1f);
        if (local < 0x10) return audio_.chip(0).read(local, input_.readIN0(vblank_));
        return audio_.chip(1).read(static_cast<u8>(local - 0x10), input_.readIN1());
    }
    if (a >= 0x4000 && a <= 0x7fff && program_rom_.size() == 0x10000) {
        const std::size_t base = (slapstic_.bank() & 1) ? 0x4000u : 0x0000u;
        return program_rom_[base + static_cast<std::size_t>(a - 0x4000)];
    }
    if (a >= 0x8000 && program_rom_.size() == 0x10000)
        return program_rom_[a];
    return 0xff;
}

u8 Bus::read(u16 a) {
    const u8 v = mappedRead(a);
    // Slapstic clocks from CPU address activity; the read uses the old bank,
    // then the access may change the bank for subsequent cycles.
    slapstic_.observe(a);
    return v;
}

void Bus::mappedWrite(u16 a, u8 value) {
    if (a <= 0x0fff) { work_ram_[a] = value; return; }
    if (a >= 0x1000 && a <= 0x1fff) { video_ram_[a - 0x1000] = value; return; }
    if (a >= 0x2000 && a <= 0x23ff) { palette_ram_[a & 0xff] = value; return; }
    if (a >= 0x2400 && a <= 0x25ff) {
        if (eeprom_unlocked_) {
            eeprom_[a & 0x1ff] = value;
            ++eeprom_writes_;
            eeprom_unlocked_ = false; // X2804 lock-after-write behavior
        }
        return;
    }
    if (a >= 0x2800 && a <= 0x2bff) {
        const u8 local = static_cast<u8>(a & 0x1f);
        ++pokey_writes_;
        if (local < 0x10) audio_.chip(0).write(local, value);
        else audio_.chip(1).write(static_cast<u8>(local - 0x10), value);
        return;
    }
    if (a >= 0x3000 && a <= 0x33ff) {
        ++watchdog_writes_;
        watchdog_strobe_ = true;
        return;
    }
    if (a >= 0x3400 && a <= 0x37ff) { eeprom_unlocked_ = true; return; }
    if (a >= 0x3800 && a <= 0x3bff) { irq_ack_ = true; return; }
    if (a >= 0x3c00 && a <= 0x3fff) {
        ++coin_writes_;
        const u8 old = coin_output_latch_;
        // Atari's driver feeds bit 5 to counter 0 and bit 4 to counter 1.
        if (!(old & 0x20u) && (value & 0x20u)) ++coin_counters_[0];
        if (!(old & 0x10u) && (value & 0x10u)) ++coin_counters_[1];
        coin_output_latch_ = value;
        return;
    }
    // Writes to ROM/unmapped regions are ignored, but still clock Slapstic.
}

void Bus::write(u16 a, u8 value) {
    mappedWrite(a, value);
    slapstic_.observe(a);
}

} // namespace board_tetris
