#pragma once
#include "../cpu/M6502.h"
#include "../audio/TetrisAudio.h"
#include "../input/TetrisInput.h"
#include "Slapstic101.h"
#include <array>
#include <vector>

namespace board_tetris {

class Bus : public M6502Bus {
public:
    Bus(TetrisAudio& audio, TetrisInput& input);
    void reset(bool coldPowerOn = true);
    void installProgramROM(const std::vector<u8>& rom) { program_rom_ = rom; }
    bool hasProgramROM() const { return program_rom_.size() == 0x10000; }

    u8 read(u16 address) override;
    void write(u16 address, u8 value) override;

    void setVblank(bool active) { vblank_ = active; }
    bool consumeIRQAck();
    bool consumeWatchdogStrobe();
    int slapsticBank() const { return slapstic_.bank(); }
    u64 pokeyWrites() const { return pokey_writes_; }
    u64 eepromWrites() const { return eeprom_writes_; }
    u64 watchdogWrites() const { return watchdog_writes_; }
    u64 coinOutputWrites() const { return coin_writes_; }
    u64 coinCounter(int index) const { return coin_counters_[static_cast<std::size_t>(index & 1)]; }

    const std::array<u8,0x1000>& videoRAM() const { return video_ram_; }
    const std::array<u8,0x100>& paletteRAM() const { return palette_ram_; }
    const std::array<u8,0x1000>& workRAM() const { return work_ram_; }
    const std::array<u8,0x200>& eeprom() const { return eeprom_; }
    void setEEPROMData(const std::array<u8,0x200>& data) { eeprom_ = data; }

private:
    u8 mappedRead(u16 address);
    void mappedWrite(u16 address, u8 value);

    TetrisAudio& audio_;
    TetrisInput& input_;
    std::vector<u8> program_rom_;
    std::array<u8,0x1000> work_ram_;
    std::array<u8,0x1000> video_ram_;
    std::array<u8,0x100> palette_ram_;
    std::array<u8,0x200> eeprom_;
    Slapstic101 slapstic_;
    bool eeprom_unlocked_;
    bool irq_ack_;
    bool vblank_;
    bool watchdog_strobe_;
    u8 coin_output_latch_;
    std::array<u64,2> coin_counters_;
    u64 watchdog_writes_;
    u64 coin_writes_;
    u64 pokey_writes_;
    u64 eeprom_writes_;
};

} // namespace board_tetris
