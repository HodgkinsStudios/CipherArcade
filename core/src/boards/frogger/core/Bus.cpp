#include "Bus.h"
#include "../input/FroggerInput.h"
#include "../audio/FroggerAudio.h"
#include "../cpu/Z80.h"

namespace board_frogger {

FroggerMainBus::FroggerMainBus()
    : input_(0), audio_(0), sound_cpu_(0), sound_latch_(0), sound_control_(0),
      ppi0_control_(0x9b), ppi1_control_(0x9b), irq_enabled_(false),
      flip_x_(false), flip_y_(false), coin0_(false), coin1_(false),
      watchdog_reads_(0) {
    rom_.fill(0xff);
    ppi0_output_.fill(0);
    ppi1_output_.fill(0);
    reset();
}

void FroggerMainBus::connect(FroggerInput* input, FroggerAudio* audio, Z80* soundCpu,
                             u8* soundLatch, u8* soundControl) {
    input_ = input;
    audio_ = audio;
    sound_cpu_ = soundCpu;
    sound_latch_ = soundLatch;
    sound_control_ = soundControl;
}

void FroggerMainBus::reset() {
    work_ram_.fill(0);
    video_ram_.fill(0);
    object_ram_.fill(0);
    ppi0_output_.fill(0);
    ppi1_output_.fill(0);
    ppi0_control_ = 0x9b; // 8255 reset: mode 0, every port configured input.
    ppi1_control_ = 0x9b;
    irq_enabled_ = false;
    flip_x_ = false;
    flip_y_ = false;
    coin0_ = false;
    coin1_ = false;
    watchdog_reads_ = 0;

    // MAME's i8255 models floating input-configured output pins as TTL high.
    // PPI1 PA/PB physically feed the sound latch/control circuitry, so this is
    // observable during reset even though CPU reads of those ports are inputs.
    if (sound_latch_) *sound_latch_ = 0xff;
    if (sound_control_) *sound_control_ = 0xff;
    if (audio_) audio_->setMuted(true);
}

void FroggerMainBus::loadProgram(const std::array<u8, 0x4000>& rom) {
    rom_ = rom;
}

bool FroggerMainBus::mirroredAddress(u16 address, u16 base) {
    // MAME frogger_map mirror(0x07e3): those address bits are not decoded.
    return (address & 0xf81c) == (base & 0xf81c);
}

u8 FroggerMainBus::readPortCMode0(u8 externalValue, u8 outputLatch, u8 control) {
    u8 result = 0;
    result |= portCUpperInput(control) ? static_cast<u8>(externalValue & 0xf0u)
                                      : static_cast<u8>(outputLatch & 0xf0u);
    result |= portCLowerInput(control) ? static_cast<u8>(externalValue & 0x0fu)
                                      : static_cast<u8>(outputLatch & 0x0fu);
    return result;
}

u8 FroggerMainBus::read8(u16 address) {
    if (address <= 0x3fff)
        return rom_[address];
    if (address >= 0x8000 && address <= 0x87ff)
        return work_ram_[address & 0x07ff];
    if (address >= 0x8800 && address <= 0x8fff) {
        ++watchdog_reads_;
        return 0xff;
    }
    if (address >= 0xa800 && address <= 0xafff)
        return video_ram_[address & 0x03ff];
    if (address >= 0xb000 && address <= 0xb7ff)
        return object_ram_[address & 0x00ff];
    if (address >= 0xc000)
        return readPpi(address);
    return 0xff;
}

void FroggerMainBus::write8(u16 address, u8 value) {
    if (address >= 0x8000 && address <= 0x87ff) {
        work_ram_[address & 0x07ff] = value;
        return;
    }
    if (address >= 0xa800 && address <= 0xafff) {
        video_ram_[address & 0x03ff] = value;
        return;
    }
    if (address >= 0xb000 && address <= 0xb7ff) {
        object_ram_[address & 0x00ff] = value;
        return;
    }
    if (address >= 0xb800 && address <= 0xbfff) {
        if (mirroredAddress(address, 0xb808)) {
            irq_enabled_ = (value & 1) != 0;
        } else if (mirroredAddress(address, 0xb80c)) {
            flip_y_ = (value & 1) != 0;
        } else if (mirroredAddress(address, 0xb810)) {
            flip_x_ = (value & 1) != 0;
        } else if (mirroredAddress(address, 0xb818)) {
            coin0_ = (value & 1) != 0;
        } else if (mirroredAddress(address, 0xb81c)) {
            coin1_ = (value & 1) != 0;
        }
        return;
    }
    if (address >= 0xc000)
        writePpi(address, value);
}

u8 FroggerMainBus::ioRead(u16 port) {
    (void)port;
    return 0xff;
}

void FroggerMainBus::ioWrite(u16 port, u8 value) {
    (void)port;
    (void)value;
}

u8 FroggerMainBus::readPpi(u16 address) {
    const u16 offset = static_cast<u16>(address - 0xc000);
    u8 result = 0xff;
    // Frogger's decode is deliberately loose; both PPIs can respond and the
    // board electrically ANDs their bus outputs.
    if (offset & 0x1000)
        result &= ppi1Read((offset >> 1) & 3);
    if (offset & 0x2000)
        result &= ppi0Read((offset >> 1) & 3);
    return result;
}

void FroggerMainBus::writePpi(u16 address, u8 value) {
    const u16 offset = static_cast<u16>(address - 0xc000);
    if (offset & 0x1000)
        ppi1Write((offset >> 1) & 3, value);
    if (offset & 0x2000)
        ppi0Write((offset >> 1) & 3, value);
}

u8 FroggerMainBus::ppi0Read(int reg) const {
    const u8 in0 = input_ ? input_->readIN0() : 0xff;
    const u8 in1 = input_ ? input_->readIN1() : 0xff;
    const u8 in2 = input_ ? input_->readIN2() : 0xff;
    switch (reg & 3) {
        case 0: return portAInput(ppi0_control_) ? in0 : ppi0_output_[0];
        case 1: return portBInput(ppi0_control_) ? in1 : ppi0_output_[1];
        case 2: return readPortCMode0(in2, ppi0_output_[2], ppi0_control_);
        default: return ppi0_control_;
    }
}

u8 FroggerMainBus::ppi1Read(int reg) const {
    // PPI1 A/B have output callbacks only.  Their input callbacks are tied low
    // by the emulated 8255 device; C is the IN3 input port.
    const u8 in3 = input_ ? input_->readIN3() : 0x00;
    switch (reg & 3) {
        case 0: return portAInput(ppi1_control_) ? 0x00 : ppi1_output_[0];
        case 1: return portBInput(ppi1_control_) ? 0x00 : ppi1_output_[1];
        case 2: return readPortCMode0(in3, ppi1_output_[2], ppi1_control_);
        default: return ppi1_control_;
    }
}

void FroggerMainBus::setPpi0Control(u8 value) {
    if (value & 0x80u) {
        ppi0_control_ = value;
        // Intel 8255 mode-set clears all output latches.
        ppi0_output_.fill(0);
    } else {
        const int bit = (value >> 1) & 7;
        const u8 mask = static_cast<u8>(1u << bit);
        if (value & 1u) ppi0_output_[2] |= mask;
        else            ppi0_output_[2] &= static_cast<u8>(~mask);
    }
}

void FroggerMainBus::driveSoundLatch(u8 value) {
    if (sound_latch_) *sound_latch_ = value;
}

void FroggerMainBus::driveSoundControl(u8 value) {
    const u8 old = sound_control_ ? *sound_control_ : 0;
    if (sound_control_) *sound_control_ = value;

    // The inverse of bit 3 clocks the sound IRQ flip-flop; it clears on M1 ack.
    if ((old & 0x08u) && !(value & 0x08u) && sound_cpu_)
        sound_cpu_->requestIrq(0xff);

    // Bit 4 is the board-wide sound disable.
    if (audio_)
        audio_->setMuted((value & 0x10u) != 0);
}

void FroggerMainBus::setPpi1Control(u8 value) {
    if (value & 0x80u) {
        ppi1_control_ = value;
        ppi1_output_.fill(0);

        // A mode-set drives output ports from their newly-cleared latches and
        // leaves input ports tri-stated/high, matching i8255 reset/mode logic.
        if (portAInput(ppi1_control_)) driveSoundLatch(0xff);
        else                           driveSoundLatch(ppi1_output_[0]);
        if (portBInput(ppi1_control_)) driveSoundControl(0xff);
        else                           driveSoundControl(ppi1_output_[1]);
    } else {
        const int bit = (value >> 1) & 7;
        const u8 mask = static_cast<u8>(1u << bit);
        if (value & 1u) ppi1_output_[2] |= mask;
        else            ppi1_output_[2] &= static_cast<u8>(~mask);
    }
}

void FroggerMainBus::ppi0Write(int reg, u8 value) {
    switch (reg & 3) {
        case 0:
            if (!portAInput(ppi0_control_)) ppi0_output_[0] = value;
            break;
        case 1:
            if (!portBInput(ppi0_control_)) ppi0_output_[1] = value;
            break;
        case 2:
            // The 8255 always updates the C output latch; input-configured bits
            // simply remain disconnected from the pins until reconfigured.
            ppi0_output_[2] = value;
            break;
        case 3:
            setPpi0Control(value);
            break;
    }
}

void FroggerMainBus::ppi1Write(int reg, u8 value) {
    switch (reg & 3) {
        case 0:
            if (!portAInput(ppi1_control_)) {
                ppi1_output_[0] = value;
                driveSoundLatch(value);
            }
            break;
        case 1:
            if (!portBInput(ppi1_control_)) {
                ppi1_output_[1] = value;
                driveSoundControl(value);
            }
            break;
        case 2:
            ppi1_output_[2] = value;
            break;
        case 3:
            setPpi1Control(value);
            break;
    }
}

FroggerSoundBus::FroggerSoundBus()
    : audio_(0), sound_cpu_(0), sound_latch_(0) {
    rom_.fill(0xff);
    reset();
}

void FroggerSoundBus::connect(FroggerAudio* audio, Z80* soundCpu, u8* soundLatch) {
    audio_ = audio;
    sound_cpu_ = soundCpu;
    sound_latch_ = soundLatch;
}

void FroggerSoundBus::reset() {
    ram_.fill(0);
}

void FroggerSoundBus::loadProgram(const std::array<u8, 0x2000>& rom) {
    rom_ = rom;
}

u8 FroggerSoundBus::read8(u16 address) {
    address &= 0x7fff;
    if (address <= 0x1fff)
        return rom_[address];
    if (address >= 0x4000 && address <= 0x5fff)
        return ram_[address & 0x03ff];
    return 0xff;
}

void FroggerSoundBus::write8(u16 address, u8 value) {
    address &= 0x7fff;
    if (address >= 0x4000 && address <= 0x5fff) {
        ram_[address & 0x03ff] = value;
        return;
    }
    if (address >= 0x6000) {
        // 0x6000-0x6fff mirrored at 0x7000; AV6..AV11 select the six
        // capacitor switches (two per AY channel).  The data byte is unused.
        if (audio_) audio_->setFilterControl(address & 0x0fff);
    }
}

u8 FroggerSoundBus::interruptAcknowledge(u8 requestedVector) {
    (void)requestedVector;
    // Konami HOLD_LINE interrupt: the sound IRQ flip-flop clears on M1 ack.
    if (sound_cpu_) sound_cpu_->clearIrq();
    return 0xff;
}

u8 FroggerSoundBus::timerValue() const {
    if (!sound_cpu_)
        return 0;

    // Konami divider chain used by Frogger, followed by Frogger's D3/D5 swap.
    u64 cycles = (sound_cpu_->totalCycles() * 8ull) % 40960ull;
    u8 hibit = 0;
    if (cycles >= 20480ull) {
        hibit = 1;
        cycles -= 20480ull;
    }
    u8 v = static_cast<u8>((hibit << 7) |
                           (((cycles >> 14) & 1) << 6) |
                           (((cycles >> 13) & 1) << 5) |
                           (((cycles >> 11) & 1) << 4) | 0x0e);
    const u8 b3 = (v >> 3) & 1;
    const u8 b5 = (v >> 5) & 1;
    v = static_cast<u8>((v & ~0x28) | (b3 << 5) | (b5 << 3));
    return v;
}

u8 FroggerSoundBus::ioRead(u16 port) {
    const u8 p = static_cast<u8>(port & 0xff);
    if ((p & 0x40) && audio_)
        return audio_->dataRead(sound_latch_ ? *sound_latch_ : 0xff, timerValue());
    return 0xff;
}

void FroggerSoundBus::ioWrite(u16 port, u8 value) {
    if (!audio_) return;
    const u8 p = static_cast<u8>(port & 0xff);
    // Frogger's deliberately partial decoder: AV6 selects AY data; otherwise
    // AV7 selects address.  If both are high, data wins (matching MAME).
    if (p & 0x40)
        audio_->dataWrite(value);
    else if (p & 0x80)
        audio_->addressWrite(value);
}

} // namespace board_frogger
