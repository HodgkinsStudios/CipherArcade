#pragma once

#include "Types.h"
#include "../cpu/Z80Bus.h"
#include <array>
#include <vector>
#include <string>

namespace board_professorpacman {

class ProfessorPacVideo;
class AstrocadeAudio;
class ProfessorPacInput;
class Z80;

class Bus : public Z80Bus {
public:
    Bus();

    void connect(ProfessorPacVideo* video, AstrocadeAudio* audio,
                 ProfessorPacInput* input, Z80* cpu);

    void powerOnReset();
    void reset();

    bool installROMs(const std::vector<u8>& mainRom,
                     const std::vector<u8>& banksRom,
                     const std::vector<u8>& epromBoard);

    u8 read8(u16 address) override;
    void write8(u16 address, u8 value) override;
    u8 ioRead(u16 port) override;
    void ioWrite(u16 port, u8 value) override;
    u8 interruptAcknowledge(u8 requestedVector) override;

    u8 peek8(u16 address) const;

    bool loadNvramFile(const std::string& path, std::string& error);
    bool saveNvramFile(const std::string& path, std::string& error) const;

    u8 interruptVector() const { return interrupt_vector_; }
    u8 interruptEnable() const { return interrupt_enable_; }
    u8 interruptScanline() const { return interrupt_scanline_; }
    u8 vblankRegister() const { return vblank_; }
    u8 videoMode() const { return video_mode_; }

    u64 watchdogKicks() const { return watchdog_kicks_; }
    u64 coinCounter0() const { return coin_counter0_; }
    u64 coinCounter1() const { return coin_counter1_; }
    u8 outputLatchBit(int bit) const { return out_latch_[static_cast<std::size_t>(bit & 7)]; }
    u8 lampLatchBit(int bit) const { return lamp_latch_[static_cast<std::size_t>(bit & 7)]; }
    u8 bank4000() const { return bank4000_; }
    u8 bank8000() const { return bank8000_; }

    const std::array<u8, 0x800>& nvram() const { return nvram_; }
    const std::array<u8, 0x1800>& workRam() const { return work_ram_; }

private:
    u8 readMapped(u16 address, bool sideEffects) const;
    void clearIrqLine();

    void videoRegisterWrite(u16 port, u8 data);
    u8 videoRegisterRead(u16 port);
    void functionGeneratorWrite(u16 offset, u8 data);

    void patternWrite(u8 offset, u8 data);
    void executeBlit();
    void incrementPatternSource(u8 curwidth, u8& ff);
    void incrementPatternDest(u8 curwidth);

    void soundWrite(int chip, u16 port, u8 data);
    u8 soundRead(u16 port);
    u8 inputMux(u8 offset) const;
    void outputLatchWrite(u8 data);
    void lampLatchWrite(u8 data);

    ProfessorPacVideo* video_;
    AstrocadeAudio* audio_;
    ProfessorPacInput* input_;
    Z80* cpu_;

    std::array<u8, 0x10000> main_rom_;
    std::array<u8, 0x20000> banks_rom_;
    std::array<u8, 0xa0000> eprom_board_;
    std::array<u8, 0x800> nvram_;
    std::array<u8, 0x1800> work_ram_;

    bool protected_write_enable_;
    u8 bank4000_;
    u8 bank8000_;

    std::array<u8, 8> colors_;
    u8 colorsplit_;
    u8 bgdata_;
    u8 vblank_;
    u8 video_mode_;
    u8 interrupt_vector_;
    u8 interrupt_enable_;
    u8 interrupt_scanline_;
    u8 vertical_feedback_;
    u8 horizontal_feedback_;

    std::array<u8, 2> funcgen_expand_color_;
    u8 funcgen_control_;
    u8 funcgen_expand_count_;
    u8 funcgen_rotate_count_;
    std::array<u8, 4> funcgen_rotate_data_;
    u8 funcgen_shift_prev_data_;
    u8 funcgen_intercept_;

    u16 pattern_source_;
    u8 pattern_mode_;
    u16 pattern_dest_;
    u8 pattern_skip_;
    u8 pattern_width_;
    u8 pattern_height_;

    std::array<u8, 8> out_latch_;
    std::array<u8, 8> lamp_latch_;
    u64 coin_counter0_;
    u64 coin_counter1_;
    u64 watchdog_kicks_;
};

} // namespace board_professorpacman
