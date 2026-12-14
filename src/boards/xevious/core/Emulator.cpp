// Created by Jacob Hodgkins
#include "Emulator.h"
#include "../rom/EmbeddedXeviousROM.h"
#include "../rom/EmbeddedNamcoMCU.h"
#include <algorithm>
#include <vector>

namespace board_xevious {
namespace {

const int kCyclesPerScanline = 192;              // 3.072 MHz / (6.144 MHz / 384)
const int kTotalScanlines = 264;
const int kCyclesPerFrame = kCyclesPerScanline * kTotalScanlines; // 50,688
const int kVblankCycle = kCyclesPerScanline * 224;
const int kSoundNmiCycle1 = kCyclesPerScanline * 64;
const int kSoundNmiCycle2 = kCyclesPerScanline * 192;
const int kSchedulerQuantum = 64;

std::vector<u8> blob(const char* name) {
    const RomBlob* rom = findEmbeddedXeviousRom(name);
    if (!rom) return std::vector<u8>();
    return std::vector<u8>(rom->data, rom->data + rom->size);
}

std::vector<u8> mcuBlob(const char* name) {
    const McuBlob* rom = findEmbeddedNamcoMcuFirmware(name);
    if (!rom) return std::vector<u8>();
    return std::vector<u8>(rom->data, rom->data + rom->size);
}

void append(std::vector<u8>& destination, const char* name) {
    const std::vector<u8> source = blob(name);
    destination.insert(destination.end(), source.begin(), source.end());
}

} // namespace

Emulator::Emulator() {
    for (int i = 0; i < 3; ++i) {
        bus_[i].attach(this, i);
        cpu_[i].connectBus(&bus_[i]);
    }
    // The custom I/O board is timed directly from main-Z80 T-states, including
    // individual memory cycles, so 06XX edges cannot drift with scheduler quantum.
    cpu_[0].connectTimingObserver(this);
    custom_io_.attach(&input_, &audio_, [this](){ cpu_[0].requestNmi(); });
    reset();
}

void Emulator::onCpuTStates(int tstates) {
    custom_io_.advanceMainTStates(tstates);
}

bool Emulator::loadEmbeddedRomSet(std::string& error) {
    if (kEmbeddedXeviousRomCount != 26) {
        error = "embedded Xevious ROM table is incomplete";
        return false;
    }
    if (!install(error)) return false;
    rom_loaded_ = true;
    reset();
    return true;
}

bool Emulator::install(std::string& error) {
    for (auto& region : rom_) region.fill(0xff);

    const std::vector<u8> fw50=mcuBlob("50xx.bin");
    const std::vector<u8> fw51=mcuBlob("51xx.bin");
    const std::vector<u8> fw54=mcuBlob("54xx.bin");
    if (!custom_io_.installFirmware(fw50,fw51,fw54)) {
        error = "Namco 50XX/51XX/54XX firmware mapping failed";
        return false;
    }

    const auto copyProgram = [&](int cpuIndex, int offset, const char* name) {
        const RomBlob* source = findEmbeddedXeviousRom(name);
        if (!source) return false;
        std::copy(source->data, source->data + source->size, rom_[cpuIndex].begin() + offset);
        return true;
    };

    if (!copyProgram(0, 0x0000, "xvi_1.3p") ||
        !copyProgram(0, 0x1000, "xvi_2.3m") ||
        !copyProgram(0, 0x2000, "xvi_3.2m") ||
        !copyProgram(0, 0x3000, "xvi_4.2l") ||
        !copyProgram(1, 0x0000, "xvi_5.3f") ||
        !copyProgram(1, 0x1000, "xvi_6.3j") ||
        !copyProgram(2, 0x0000, "xvi_7.2c")) {
        error = "program ROM mapping failed";
        return false;
    }

    const std::vector<u8> foreground = blob("xvi_12.3b");

    std::vector<u8> background;
    append(background, "xvi_13.3c");
    append(background, "xvi_14.3d");

    std::vector<u8> sprites;
    append(sprites, "xvi_15.4m");
    append(sprites, "xvi_17.4p");
    append(sprites, "xvi_16.4n");
    append(sprites, "xvi_18.4r");

    bgdata_.clear();
    append(bgdata_, "xvi_9.2a");
    append(bgdata_, "xvi_10.2b");
    append(bgdata_, "xvi_11.2c");

    std::vector<u8> paletteProms;
    append(paletteProms, "xvi-8.6a");
    append(paletteProms, "xvi-9.6d");
    append(paletteProms, "xvi-10.6e");
    append(paletteProms, "xvi-7.4h");
    append(paletteProms, "xvi-6.4f");
    append(paletteProms, "xvi-4.3l");
    append(paletteProms, "xvi-5.3m");

    video_.installGfx(foreground, background, sprites, paletteProms);
    audio_.setWaveformPROM(blob("xvi-2.7n"));
    return true;
}

void Emulator::reset() {
    for (auto& cpu : cpu_) cpu.reset();
    work_.fill(0);
    sr1_.fill(0);
    sr2_.fill(0);
    sr3_.fill(0);
    fgc_.fill(0);
    bgc_.fill(0);
    fgv_.fill(0);
    bgv_.fill(0);

    input_.reset();
    audio_.reset();
    if (rom_loaded_) audio_.setWaveformPROM(blob("xvi-2.7n"));
    video_.reset();

    sub_reset_ = true;
    irq1_ = false;
    irq2_ = false;
    sound_nmi_ = false;
    flip_ = false;
    bs_[0] = bs_[1] = 0;
    bgx_ = fgx_ = bgy_ = fgy_ = 0;
    frame_counter_ = 0;
    cpu_cycle_balance_.fill(0);
    custom_io_.machineReset();
}

u8 XeviousBus::read8(u16 address) {
    return emu_ ? emu_->busRead(cpu_, address) : 0xff;
}

void XeviousBus::write8(u16 address, u8 value) {
    if (emu_) emu_->busWrite(cpu_, address, value);
}

u8 Emulator::backgroundRead(u16 offset) const {
    if (bgdata_.size() < 0x4000) return 0xff;

    const u8* rom2a = &bgdata_[0x0000];
    const u8* rom2b = &bgdata_[0x1000];
    const u8* rom2c = &bgdata_[0x3000];
    const int address2b = ((bs_[1] & 0x7e) << 6) | ((bs_[0] & 0xfe) >> 1);

    int data1;
    if (address2b & 1)
        data1 = ((rom2a[address2b >> 1] & 0xf0) << 4) | rom2b[address2b];
    else
        data1 = ((rom2a[address2b >> 1] & 0x0f) << 8) | rom2b[address2b];

    int address2c = ((data1 & 0x1ff) << 2) | ((bs_[1] & 1) << 1) | (bs_[0] & 1);
    if (data1 & 0x400) address2c ^= 1;
    if (data1 & 0x200) address2c ^= 2;

    if (offset & 1) return rom2c[address2c | 0x800];

    int data2 = rom2c[address2c];
    data2 = ((data2 & 0x40) << 1) | ((data2 & 0x80) >> 1) | (data2 & 0x3f);
    if (data1 & 0x400) data2 ^= 0x40;
    if (data1 & 0x200) data2 ^= 0x80;
    return u8(data2);
}

u8 Emulator::busRead(int cpuIndex, u16 address) {
    if (address < 0x4000) return rom_[cpuIndex][address];

    if (address >= 0x6800 && address <= 0x6807) {
        const int bit = address & 7;
        const int bit0 = (input_.readDSWB() >> bit) & 1;
        const int bit1 = (input_.readDSWA() >> bit) & 1;
        return u8(bit0 | (bit1 << 1));
    }

    if (address >= 0x7000 && address <= 0x70ff) return custom_io_.readData();
    if (address == 0x7100) return custom_io_.control();
    if (address >= 0x7800 && address <= 0x7fff) return work_[address & 0x7ff];
    if (address >= 0x8000 && address <= 0x87ff) return sr1_[address & 0x7ff];
    if (address >= 0x9000 && address <= 0x97ff) return sr2_[address & 0x7ff];
    if (address >= 0xa000 && address <= 0xa7ff) return sr3_[address & 0x7ff];
    if (address >= 0xb000 && address <= 0xb7ff) return fgc_[address & 0x7ff];
    if (address >= 0xb800 && address <= 0xbfff) return bgc_[address & 0x7ff];
    if (address >= 0xc000 && address <= 0xc7ff) return fgv_[address & 0x7ff];
    if (address >= 0xc800 && address <= 0xcfff) return bgv_[address & 0x7ff];
    if (address >= 0xf000) return backgroundRead(address - 0xf000);
    return 0xff;
}

void Emulator::busWrite(int, u16 address, u8 value) {
    if (address >= 0x6800 && address <= 0x681f) {
        audio_.writeRegister(address & 0x1f, value);
        return;
    }

    if (address >= 0x6820 && address <= 0x6827) {
        const int output = address & 7;
        const bool state = (value & 1) != 0;
        switch (output) {
            case 0:
                irq1_ = state;
                if (!state) cpu_[0].clearIrq();
                break;
            case 1:
                irq2_ = state;
                if (!state) cpu_[1].clearIrq();
                break;
            case 2:
                // Namco NMION is active low on this board family.
                sound_nmi_ = !state;
                break;
            case 3: {
                const bool wasReset = sub_reset_;
                sub_reset_ = !state;
                if (sub_reset_) {
                    cpu_[1].reset();
                    cpu_[2].reset();
                    custom_io_.setResetLine(true);
                } else if (wasReset) {
                    cpu_[1].reset();
                    cpu_[2].reset();
                    custom_io_.setResetLine(false);
                }
                break;
            }
            default:
                break;
        }
        return;
    }

    if (address == 0x6830) return; // watchdog kick
    if (address >= 0x7000 && address <= 0x70ff) {
        custom_io_.writeData(value);
        return;
    }
    if (address == 0x7100) {
        custom_io_.writeControl(value);
        return;
    }
    if (address >= 0x7800 && address <= 0x7fff) {
        work_[address & 0x7ff] = value;
        return;
    }
    if (address >= 0x8000 && address <= 0x87ff) {
        sr1_[address & 0x7ff] = value;
        return;
    }
    if (address >= 0x9000 && address <= 0x97ff) {
        sr2_[address & 0x7ff] = value;
        return;
    }
    if (address >= 0xa000 && address <= 0xa7ff) {
        sr3_[address & 0x7ff] = value;
        return;
    }
    if (address >= 0xb000 && address <= 0xb7ff) {
        fgc_[address & 0x7ff] = value;
        return;
    }
    if (address >= 0xb800 && address <= 0xbfff) {
        bgc_[address & 0x7ff] = value;
        return;
    }
    if (address >= 0xc000 && address <= 0xc7ff) {
        fgv_[address & 0x7ff] = value;
        return;
    }
    if (address >= 0xc800 && address <= 0xcfff) {
        bgv_[address & 0x7ff] = value;
        return;
    }

    if (address >= 0xd000 && address <= 0xd07f) {
        const int offset = address - 0xd000;
        const int reg = (offset & 0xf0) >> 4;
        const int scroll = int(value) + ((offset & 1) << 8);
        switch (reg) {
            case 0: bgx_ = scroll; break;
            case 1: fgx_ = scroll; break;
            case 2: bgy_ = scroll; break;
            case 3: fgy_ = scroll; break;
            case 7: flip_ = (scroll & 1) != 0; break;
            default: break;
        }
        return;
    }

    if (address >= 0xf000) bs_[address & 1] = value;
}

void Emulator::runCpuBudget(int cpuIndex, int cycles) {
    if (cpuIndex && sub_reset_) { cpu_cycle_balance_[cpuIndex] = 0; return; }
    int& balance = cpu_cycle_balance_[cpuIndex];
    balance += cycles;
    while (balance > 0) {
        int stepCycles = cpu_[cpuIndex].step();
        if (stepCycles <= 0) stepCycles = 4;
        balance -= stepCycles;
    }
}

void Emulator::render() {
    video_.render(sr1_, sr2_, sr3_, fgc_, bgc_, fgv_, bgv_,
                  bgx_, fgx_, bgy_, fgy_, flip_);
}

void Emulator::runFrame() {
    if (!rom_loaded_) return;

    // VBLANK callback also clocks the real 51XX timer input.
    custom_io_.vblank(false);
    int elapsed = 0;
    bool vblankTriggered = false;
    bool soundNmi1Triggered = false;
    bool soundNmi2Triggered = false;

    while (elapsed < kCyclesPerFrame) {
        int target = std::min(elapsed + kSchedulerQuantum, kCyclesPerFrame);
        if (!soundNmi1Triggered && elapsed < kSoundNmiCycle1 && kSoundNmiCycle1 < target)
            target = kSoundNmiCycle1;
        if (!soundNmi2Triggered && elapsed < kSoundNmiCycle2 && kSoundNmiCycle2 < target)
            target = kSoundNmiCycle2;
        if (!vblankTriggered && elapsed < kVblankCycle && kVblankCycle < target)
            target = kVblankCycle;

        const int quantum = target - elapsed;
        runCpuBudget(0, quantum);
        runCpuBudget(1, quantum);
        runCpuBudget(2, quantum);
        audio_.tick(quantum);
        elapsed = target;

        if (!soundNmi1Triggered && elapsed == kSoundNmiCycle1) {
            if (!sub_reset_ && sound_nmi_) cpu_[2].requestNmi();
            soundNmi1Triggered = true;
        }
        if (!soundNmi2Triggered && elapsed == kSoundNmiCycle2) {
            if (!sub_reset_ && sound_nmi_) cpu_[2].requestNmi();
            soundNmi2Triggered = true;
        }
        if (!vblankTriggered && elapsed == kVblankCycle) {
            custom_io_.vblank(true);
            if (irq1_) cpu_[0].requestIrq(0xff);
            if (irq2_ && !sub_reset_) cpu_[1].requestIrq(0xff);
            vblankTriggered = true;
        }
    }

    render();
    ++frame_counter_;
}

} // namespace board_xevious
