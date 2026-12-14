#include "Bus.h"
#include "../video/ProfessorPacVideo.h"
#include "../audio/AstrocadeAudio.h"
#include "../input/ProfessorPacInput.h"
#include "../cpu/Z80.h"
#include <algorithm>
#include <fstream>

namespace board_professorpacman {

Bus::Bus()
    : video_(0), audio_(0), input_(0), cpu_(0),
      protected_write_enable_(false), bank4000_(0), bank8000_(0),
      colorsplit_(0), bgdata_(0), vblank_(0), video_mode_(0),
      interrupt_vector_(0), interrupt_enable_(0), interrupt_scanline_(0),
      vertical_feedback_(0), horizontal_feedback_(0),
      funcgen_control_(0), funcgen_expand_count_(0), funcgen_rotate_count_(0),
      funcgen_shift_prev_data_(0), funcgen_intercept_(0),
      pattern_source_(0), pattern_mode_(0), pattern_dest_(0), pattern_skip_(0),
      pattern_width_(0), pattern_height_(0),
      coin_counter0_(0), coin_counter1_(0), watchdog_kicks_(0) {
    main_rom_.fill(0xff);
    banks_rom_.fill(0xff);
    eprom_board_.fill(0xff);
    // A newly constructed machine starts with a blank battery image. Subsequent
    // power cycles must preserve NVRAM just like the physical HM6116 + battery.
    nvram_.fill(0);
    powerOnReset();
}

void Bus::connect(ProfessorPacVideo* video, AstrocadeAudio* audio,
                  ProfessorPacInput* input, Z80* cpu) {
    video_ = video;
    audio_ = audio;
    input_ = input;
    cpu_ = cpu;
}

void Bus::clearIrqLine() {
    if (cpu_) cpu_->clearIrq();
}

void Bus::powerOnReset() {
    // Battery-backed NVRAM survives loss of main board power. Volatile work
    // RAM and external counters do not.
    work_ram_.fill(0);
    coin_counter0_ = coin_counter1_ = 0;
    watchdog_kicks_ = 0;
    reset();
}

void Bus::reset() {
    protected_write_enable_ = false;
    bank4000_ = 0;
    bank8000_ = 0;

    colors_.fill(0);
    colorsplit_ = 0;
    bgdata_ = 0;
    vblank_ = 0;
    video_mode_ = 0;
    interrupt_vector_ = 0;
    interrupt_enable_ = 0;
    interrupt_scanline_ = 0;
    vertical_feedback_ = 0;
    horizontal_feedback_ = 0;

    funcgen_expand_color_.fill(0);
    funcgen_control_ = 0;
    funcgen_expand_count_ = 0;
    funcgen_rotate_count_ = 0;
    funcgen_rotate_data_.fill(0);
    funcgen_shift_prev_data_ = 0;
    funcgen_intercept_ = 0;

    pattern_source_ = 0;
    pattern_mode_ = 0;
    pattern_dest_ = 0;
    pattern_skip_ = 0;
    pattern_width_ = 0;
    pattern_height_ = 0;

    out_latch_.fill(0);
    lamp_latch_.fill(0);
    clearIrqLine();
}

bool Bus::installROMs(const std::vector<u8>& mainRom,
                      const std::vector<u8>& banksRom,
                      const std::vector<u8>& epromBoard) {
    if (mainRom.size() != main_rom_.size() ||
        banksRom.size() != banks_rom_.size() ||
        epromBoard.size() != eprom_board_.size())
        return false;
    std::copy(mainRom.begin(), mainRom.end(), main_rom_.begin());
    std::copy(banksRom.begin(), banksRom.end(), banks_rom_.begin());
    std::copy(epromBoard.begin(), epromBoard.end(), eprom_board_.begin());
    return true;
}

u8 Bus::readMapped(u16 a, bool sideEffects) const {
    if (a < 0x4000)
        return main_rom_[a];

    if (a < 0x8000) {
        const u16 off = static_cast<u16>(a - 0x4000);
        if (bank4000_ == 0)
            return video_ ? video_->readVram(off) : 0xff;
        if (bank4000_ == 1)
            return banks_rom_[0x08000u + off];
        if (bank4000_ == 2)
            return banks_rom_[0x10000u + off];
        if (bank4000_ == 3)
            return banks_rom_[0x18000u + off];

        const int questionBank = static_cast<int>(bank4000_) - 4;
        if (questionBank >= 0 && questionBank < 0x28)
            return eprom_board_[static_cast<std::size_t>(questionBank) * 0x4000u + off];
        return 0xff;
    }

    if (a < 0xc000) {
        const std::size_t base = 0x04000u + static_cast<std::size_t>(bank8000_ & 3) * 0x8000u;
        return banks_rom_[base + static_cast<std::size_t>(a - 0x8000)];
    }

    if (a < 0xe000)
        return main_rom_[a];

    if (a < 0xe800) {
        // The first 512 bytes are protected by a one-shot write enable. A
        // protected read clears that one-shot on the physical board.
        if (sideEffects && a < 0xe200)
            const_cast<Bus*>(this)->protected_write_enable_ = false;
        return nvram_[a - 0xe000];
    }

    return work_ram_[a - 0xe800];
}


bool Bus::loadNvramFile(const std::string& path, std::string& error) {
    std::ifstream in(path.c_str(), std::ios::binary);
    if (!in) { error = "could not open NVRAM file"; return false; }
    std::array<u8, 0x800> temp;
    in.read(reinterpret_cast<char*>(temp.data()), static_cast<std::streamsize>(temp.size()));
    if (in.gcount() != static_cast<std::streamsize>(temp.size())) {
        error = "NVRAM file has the wrong size (expected 2048 bytes)";
        return false;
    }
    char extra = 0;
    if (in.read(&extra, 1)) {
        error = "NVRAM file has the wrong size (expected 2048 bytes)";
        return false;
    }
    nvram_ = temp;
    error.clear();
    return true;
}

bool Bus::saveNvramFile(const std::string& path, std::string& error) const {
    std::ofstream out(path.c_str(), std::ios::binary | std::ios::trunc);
    if (!out) { error = "could not create NVRAM file"; return false; }
    out.write(reinterpret_cast<const char*>(nvram_.data()), static_cast<std::streamsize>(nvram_.size()));
    if (!out) { error = "could not write complete NVRAM file"; return false; }
    error.clear();
    return true;
}

u8 Bus::read8(u16 address) {
    return readMapped(address, true);
}

u8 Bus::peek8(u16 address) const {
    return readMapped(address, false);
}

void Bus::write8(u16 a, u8 v) {
    if (a < 0x4000) {
        functionGeneratorWrite(a, v);
        return;
    }
    if (a < 0x8000) {
        if (video_) video_->writeVram(static_cast<u16>(a - 0x4000), v);
        return;
    }
    if (a >= 0xe000 && a < 0xe200) {
        if (protected_write_enable_) nvram_[a - 0xe000] = v;
        protected_write_enable_ = false;
        return;
    }
    if (a >= 0xe200 && a < 0xe800) {
        nvram_[a - 0xe000] = v;
        return;
    }
    if (a >= 0xe800) {
        work_ram_[a - 0xe800] = v;
        return;
    }
}

u8 Bus::interruptAcknowledge(u8 requestedVector) {
    (void)requestedVector;
    const u8 vector = interrupt_vector_;
    clearIrqLine();
    return vector;
}

u8 Bus::inputMux(u8 offset) const {
    if (!input_) return 0xff;
    switch (offset & 3) {
        case 0: return input_->readP1();
        case 1: return input_->readP2();
        case 2: return input_->readP3();
        case 3: return input_->readP4();
    }
    return 0xff;
}

void Bus::outputLatchWrite(u8 data) {
    for (int i = 0; i < 8; ++i) {
        const u8 now = static_cast<u8>((data >> i) & 1);
        if (i == 0 && now && !out_latch_[0]) ++coin_counter0_;
        if (i == 1 && now && !out_latch_[1]) ++coin_counter1_;
        out_latch_[static_cast<std::size_t>(i)] = now;
    }
}

void Bus::lampLatchWrite(u8 data) {
    for (int i = 0; i < 8; ++i)
        lamp_latch_[static_cast<std::size_t>(i)] = static_cast<u8>((data >> i) & 1);
}

u8 Bus::soundRead(u16 port) {
    const u8 low = static_cast<u8>(port & 0xff);
    const u8 offset = static_cast<u8>(low - 0x10);

    if (offset < 8) {
        // Active-high SO strobes. Professor Pac-Man wires SO0 to watchdog,
        // SO4 to the coin/LED output latch and SO5 to the answer lamps.
        const u8 highData = static_cast<u8>(port >> 8);
        if (offset == 0) ++watchdog_kicks_;
        else if (offset == 4) outputLatchWrite(highData);
        else if (offset == 5) lampLatchWrite(highData);
        return inputMux(offset);
    }
    if (offset >= 0x0c)
        return 0x00; // no potentiometers are connected for Professor Pac-Man
    return 0xff;
}

void Bus::soundWrite(int chip, u16 port, u8 data) {
    if (!audio_) return;
    u16 offset = static_cast<u16>((port & 0xff) - (chip == 0 ? 0x10 : 0x50));
    u8 reg;
    if (offset & 8)
        reg = static_cast<u8>((port >> 8) & 7);
    else
        reg = static_cast<u8>(offset & 7);
    audio_->writeRegister(chip, reg, data);
}

u8 Bus::videoRegisterRead(u16 port) {
    const u8 off = static_cast<u8>(port & 0xff);
    switch (off) {
        case 0x08: {
            const u8 r = funcgen_intercept_;
            funcgen_intercept_ = 0;
            return r;
        }
        case 0x0e: return vertical_feedback_;
        case 0x0f: return horizontal_feedback_;
        default: return 0xff;
    }
}

void Bus::videoRegisterWrite(u16 port, u8 data) {
    const u8 off = static_cast<u8>(port & 0xff);
    if (off <= 0x07) {
        colors_[off] = data;
        return;
    }

    switch (off) {
        case 0x08:
            video_mode_ = data & 1;
            break;
        case 0x09:
            colorsplit_ = static_cast<u8>(2 * (data & 0x3f));
            bgdata_ = static_cast<u8>(((data & 0xc0) >> 6) * 0x55);
            break;
        case 0x0a:
            vblank_ = data;
            break;
        case 0x0b:
            colors_[(port >> 8) & 7] = data;
            break;
        case 0x0c:
            funcgen_control_ = data;
            funcgen_expand_count_ = 0;
            funcgen_rotate_count_ = 0;
            funcgen_shift_prev_data_ = 0;
            break;
        case 0x0d:
            interrupt_vector_ = data;
            clearIrqLine();
            break;
        case 0x0e:
            interrupt_enable_ = data;
            clearIrqLine();
            break;
        case 0x0f:
            interrupt_scanline_ = data;
            clearIrqLine();
            break;
        default:
            break;
    }
}

void Bus::functionGeneratorWrite(u16 offset, u8 data) {
    u8 prev = 0;

    if (funcgen_control_ & 0x08) {
        funcgen_expand_count_ ^= 1;
        data = static_cast<u8>(data >> (4 * funcgen_expand_count_));
        data = static_cast<u8>(
            (funcgen_expand_color_[(data >> 3) & 1] << 6) |
            (funcgen_expand_color_[(data >> 2) & 1] << 4) |
            (funcgen_expand_color_[(data >> 1) & 1] << 2) |
            (funcgen_expand_color_[(data >> 0) & 1] << 0));
    }

    prev = funcgen_shift_prev_data_;
    funcgen_shift_prev_data_ = data;

    if (funcgen_control_ & 0x04) {
        if ((funcgen_rotate_count_ & 4) == 0) {
            funcgen_rotate_data_[funcgen_rotate_count_++ & 3] = data;
            return;
        } else {
            const u8 shift = static_cast<u8>(2 * (~funcgen_rotate_count_++ & 3));
            data = static_cast<u8>(
                (((funcgen_rotate_data_[3] >> shift) & 3) << 6) |
                (((funcgen_rotate_data_[2] >> shift) & 3) << 4) |
                (((funcgen_rotate_data_[1] >> shift) & 3) << 2) |
                (((funcgen_rotate_data_[0] >> shift) & 3) << 0));
        }
    } else {
        const u8 shift = static_cast<u8>(2 * (funcgen_control_ & 3));
        if (shift != 0)
            data = static_cast<u8>((data >> shift) | (prev << (8 - shift)));
    }

    if (funcgen_control_ & 0x40)
        data = static_cast<u8>((data >> 6) | ((data >> 2) & 0x0c) |
                               ((data << 2) & 0x30) | (data << 6));

    if (funcgen_control_ & 0x30) {
        const u8 olddata = read8(static_cast<u16>(0x4000 + offset));
        funcgen_intercept_ &= 0x0f;
        if ((olddata & 0xc0) && (data & 0xc0)) funcgen_intercept_ |= 0x11;
        if ((olddata & 0x30) && (data & 0x30)) funcgen_intercept_ |= 0x22;
        if ((olddata & 0x0c) && (data & 0x0c)) funcgen_intercept_ |= 0x44;
        if ((olddata & 0x03) && (data & 0x03)) funcgen_intercept_ |= 0x88;

        if (funcgen_control_ & 0x10) data = static_cast<u8>(data | olddata);
        else if (funcgen_control_ & 0x20) data = static_cast<u8>(data ^ olddata);
    }

    write8(static_cast<u16>(0x4000 + offset), data);
}

void Bus::incrementPatternSource(u8 curwidth, u8& ff) {
    if (ff && (pattern_mode_ & 0x04) != 0 &&
        (curwidth != 0 || (pattern_mode_ & 0x08) == 0))
        ++pattern_source_;
    if (pattern_mode_ & 0x02) ff ^= 1;
}

void Bus::incrementPatternDest(u8 curwidth) {
    if (curwidth == 0) return;
    if (pattern_mode_ & 0x20) ++pattern_dest_;
    else --pattern_dest_;
}

void Bus::executeBlit() {
    u8 ff = 0;
    if ((pattern_mode_ & 0x02) == 0) ff = 1;
    int cycles = 0;

    do {
        u8 curwidth = pattern_width_;
        do {
            u16 busaddr = (pattern_mode_ & 0x01) == 0 ? pattern_source_ : pattern_dest_;
            u8 busdata;
            if (curwidth == 0 && (pattern_mode_ & 0x08))
                busdata = 0;
            else
                busdata = read8(busaddr);

            if ((pattern_mode_ & 0x01) == 0) incrementPatternSource(curwidth, ff);
            else incrementPatternDest(curwidth);

            busaddr = (pattern_mode_ & 0x01) != 0 ? pattern_source_ : pattern_dest_;
            write8(busaddr, busdata);

            if ((pattern_mode_ & 0x01) == 0) incrementPatternDest(curwidth);
            else incrementPatternSource(curwidth, ff);

            cycles += 4;
        } while (curwidth-- != 0);

        const u16 carry = static_cast<u16>(((pattern_dest_ & 0xff) + pattern_skip_) & 0x100);
        pattern_dest_ = static_cast<u16>((pattern_dest_ & 0xff00) |
                          ((pattern_dest_ + pattern_skip_) & 0xff));
        if ((pattern_mode_ & 0x10) == 0)
            pattern_dest_ = static_cast<u16>(pattern_dest_ + carry);
        else
            pattern_dest_ = static_cast<u16>(pattern_dest_ - (carry ^ 0x100));
    } while (pattern_height_-- != 0);

    // Pattern board owns the system bus for four Z80 clocks per transferred byte.
    if (cpu_ && cycles > 0) cpu_->addWaitStates(cycles);
}

void Bus::patternWrite(u8 offset, u8 data) {
    switch (offset) {
        case 0:
            pattern_source_ = static_cast<u16>((pattern_source_ & 0xff00) | data);
            break;
        case 1:
            pattern_source_ = static_cast<u16>((pattern_source_ & 0x00ff) | (static_cast<u16>(data) << 8));
            break;
        case 2:
            pattern_mode_ = data & 0x3f;
            pattern_dest_ &= 0xff00;
            break;
        case 3:
            pattern_skip_ = data;
            break;
        case 4:
            pattern_dest_ = static_cast<u16>(((pattern_dest_ + pattern_skip_) & 0xff) |
                                             (static_cast<u16>(data) << 8));
            break;
        case 5:
            pattern_width_ = data;
            break;
        case 6:
            pattern_height_ = data;
            executeBlit();
            break;
        default:
            break;
    }
}

u8 Bus::ioRead(u16 port) {
    const u8 low = static_cast<u8>(port & 0xff);

    if (low <= 0x0f)
        return videoRegisterRead(port);

    if (low >= 0x10 && low <= 0x1f)
        return soundRead(port);

    if (low == 0xc3 && video_)
        return video_->interceptRead();

    return 0xff;
}

void Bus::ioWrite(u16 port, u8 value) {
    const u8 low = static_cast<u8>(port & 0xff);

    if (low <= 0x0f) {
        videoRegisterWrite(port, value);
        return;
    }
    if (low >= 0x10 && low <= 0x18) {
        soundWrite(0, port, value);
        return;
    }
    if (low == 0x19) {
        funcgen_expand_color_[0] = value & 0x03;
        funcgen_expand_color_[1] = (value >> 2) & 0x03;
        return;
    }
    if (low >= 0x50 && low <= 0x58) {
        soundWrite(1, port, value);
        return;
    }
    if (low >= 0x78 && low <= 0x7e) {
        patternWrite(static_cast<u8>(low - 0x78), value);
        return;
    }

    // Protected RAM enable is intentionally decoded from the complete 16-bit
    // Z80 I/O address, not merely port 0x5b.
    if (port == 0xa55b) {
        protected_write_enable_ = true;
        return;
    }

    if (low == 0xbf) {
        if (video_) video_->pageSelectWrite(value);
        return;
    }
    if (low >= 0xc0 && low <= 0xc5) {
        if (video_) video_->screenControlWrite(static_cast<u8>(low - 0xc0), value);
        return;
    }
    if (low == 0xf3) {
        const u8 bank = static_cast<u8>((value >> 5) & 3);
        bank4000_ = bank;
        bank8000_ = bank;
        if (value & 0x80) {
            const int qbank = static_cast<int>(value) - 0x80;
            bank4000_ = static_cast<u8>(4 + (qbank < 0x28 ? qbank : 0x28));
        }
        return;
    }
}

} // namespace board_professorpacman
