#include "Bus.h"
#include "../audio/PacmanAudio.h"
#include "../input/PacmanInput.h"
#include "../video/PacmanVideo.h"
#include "../debug/InspectionHub.h"
#include "../cpu/Z80.h"
#include <algorithm>

namespace board_pengo {

namespace {
// Sega 315-5010 conversion table from MAME's segacrpt_device implementation.
// Even rows are M1/opcode translations; odd rows are ordinary data reads.
static const u8 k3155010[32][4] = {
    {0xa0,0x80,0xa8,0x88}, {0x28,0xa8,0x08,0x88},
    {0x28,0xa8,0x08,0x88}, {0xa0,0x80,0xa8,0x88},
    {0xa0,0x80,0x20,0x00}, {0xa0,0x80,0x20,0x00},
    {0x08,0x28,0x88,0xa8}, {0xa0,0x80,0xa8,0x88},
    {0x08,0x00,0x88,0x80}, {0x28,0xa8,0x08,0x88},
    {0xa0,0x80,0x20,0x00}, {0x08,0x00,0x88,0x80},
    {0xa0,0x80,0x20,0x00}, {0xa0,0x80,0x20,0x00},
    {0xa0,0x80,0x20,0x00}, {0x00,0x08,0x20,0x28},
    {0x88,0x80,0x08,0x00}, {0xa0,0x80,0x20,0x00},
    {0x88,0x80,0x08,0x00}, {0x00,0x08,0x20,0x28},
    {0x08,0x28,0x88,0xa8}, {0x08,0x28,0x88,0xa8},
    {0xa0,0x80,0xa8,0x88}, {0xa0,0x80,0x20,0x00},
    {0x08,0x00,0x88,0x80}, {0x88,0x80,0x08,0x00},
    {0x00,0x08,0x20,0x28}, {0x88,0x80,0x08,0x00},
    {0x08,0x28,0x88,0xa8}, {0x08,0x28,0x88,0xa8},
    {0x08,0x00,0x88,0x80}, {0xa0,0x80,0x20,0x00}
};
}

Bus::Bus()
    : video_(0), audio_(0), input_(0), inspection_(0), cpu_(0),
      irq_enable_(false), sound_enable_(false), flip_screen_(false),
      palette_bank_(false), colortable_bank_(false), gfx_bank_(false),
      interrupt_vector_(0xFF), watchdog_writes_(0) {
    rom_data_.fill(0xFF);
    rom_opcodes_.fill(0xFF);
    powerOnReset();
}

void Bus::connect(PacmanVideo* video, PacmanAudio* audio, PacmanInput* input,
                  InspectionHub* inspection, Z80* cpu) {
    video_ = video;
    audio_ = audio;
    input_ = input;
    inspection_ = inspection;
    cpu_ = cpu;
}

void Bus::resetLatches() {
    irq_enable_ = false;
    sound_enable_ = false;
    flip_screen_ = false;
    palette_bank_ = false;
    colortable_bank_ = false;
    gfx_bank_ = false;
    interrupt_vector_ = 0xFF; // Pengo has no Pac-Man sync-bus vector latch.
    output_latch_.fill(0);
    if (cpu_) cpu_->clearIrq();
    if (audio_) audio_->setEnabled(false);
    if (video_) {
        video_->setFlipScreen(false);
        video_->setPaletteBank(false);
        video_->setColorTableBank(false);
        video_->setGraphicsBank(false);
    }
}

void Bus::powerOnReset() {
    video_ram_.fill(0);
    color_ram_.fill(0);
    work_ram_.fill(0);
    sprite_ram_.fill(0);
    sprite_coords_.fill(0);
    coin_counter_pulses_.fill(0);
    watchdog_writes_ = 0;
    resetLatches();
}

void Bus::reset() { resetLatches(); }

BusStateSnapshot Bus::captureState() const {
    BusStateSnapshot s;
    s.video_ram = video_ram_;
    s.color_ram = color_ram_;
    s.work_ram = work_ram_;
    s.sprite_ram = sprite_ram_;
    s.sprite_coords = sprite_coords_;
    s.irq_enable = irq_enable_;
    s.sound_enable = sound_enable_;
    s.flip_screen = flip_screen_;
    s.palette_bank = palette_bank_;
    s.colortable_bank = colortable_bank_;
    s.gfx_bank = gfx_bank_;
    s.interrupt_vector = interrupt_vector_;
    s.output_latch = output_latch_;
    s.coin_counter_pulses = coin_counter_pulses_;
    s.watchdog_writes = watchdog_writes_;
    return s;
}

void Bus::restoreState(const BusStateSnapshot& s) {
    video_ram_ = s.video_ram;
    color_ram_ = s.color_ram;
    work_ram_ = s.work_ram;
    sprite_ram_ = s.sprite_ram;
    sprite_coords_ = s.sprite_coords;
    irq_enable_ = s.irq_enable;
    sound_enable_ = s.sound_enable;
    flip_screen_ = s.flip_screen;
    palette_bank_ = s.palette_bank;
    colortable_bank_ = s.colortable_bank;
    gfx_bank_ = s.gfx_bank;
    interrupt_vector_ = 0xFF;
    output_latch_ = s.output_latch;
    coin_counter_pulses_ = s.coin_counter_pulses;
    watchdog_writes_ = s.watchdog_writes;
    if (audio_) audio_->setEnabled(sound_enable_);
    if (video_) {
        video_->setFlipScreen(flip_screen_);
        video_->setPaletteBank(palette_bank_);
        video_->setColorTableBank(colortable_bank_);
        video_->setGraphicsBank(gfx_bank_);
    }
}

void Bus::decode3155010(const std::vector<u8>& encryptedRom) {
    for (unsigned a = 0; a < 0x8000; ++a) {
        const u8 src = encryptedRom[a];
        int row = (a & 1u) + (((a >> 4) & 1u) << 1) +
                  (((a >> 8) & 1u) << 2) + (((a >> 12) & 1u) << 3);
        int col = ((src >> 3) & 1) + (((src >> 5) & 1) << 1);
        u8 xorval = 0;
        if (src & 0x80) {
            col = 3 - col;
            xorval = 0xA8;
        }
        rom_opcodes_[a] = static_cast<u8>((src & ~0xA8u) | (k3155010[2 * row][col] ^ xorval));
        rom_data_[a] = static_cast<u8>((src & ~0xA8u) | (k3155010[2 * row + 1][col] ^ xorval));
    }
}

bool Bus::installProgramROM(const std::vector<u8>& encryptedRom) {
    if (encryptedRom.size() != 0x8000) return false;
    decode3155010(encryptedRom);
    return true;
}

u8 Bus::peekDecoded(u16 a) const {
    if (a <= 0x7FFF) return rom_data_[a];
    if (a >= 0x8000 && a <= 0x83FF) return video_ram_[a - 0x8000];
    if (a >= 0x8400 && a <= 0x87FF) return color_ram_[a - 0x8400];
    if (a >= 0x8800 && a <= 0x8FEF) return work_ram_[a - 0x8800];
    if (a >= 0x8FF0 && a <= 0x8FFF) return sprite_ram_[a - 0x8FF0];
    if (input_) {
        if (a >= 0x9000 && a <= 0x903F) return input_->readDSW2();
        if (a >= 0x9040 && a <= 0x907F) return input_->readDSW1();
        if (a >= 0x9080 && a <= 0x90BF) return input_->readIN1();
        if (a >= 0x90C0 && a <= 0x90FF) return input_->readIN0();
    }
    return 0xFF;
}

u8 Bus::peek8(u16 address) const { return peekDecoded(address); }

u8 Bus::read8(u16 a) {
    const u8 value = peekDecoded(a);
    if (inspection_ && inspection_->traceReads()) inspection_->onMemoryRead(a, value);
    return value;
}

u8 Bus::fetchOpcode8(u16 a) {
    u8 value;
    // 315-5010 only decrypts the 0000-7fff ROM area on M1. Opcode execution
    // from RAM above 8000 remains ordinary memory, exactly as on the device.
    if (a <= 0x7FFF) value = rom_opcodes_[a];
    else value = peekDecoded(a);
    if (inspection_ && inspection_->traceReads()) inspection_->onMemoryRead(a, value);
    return value;
}

void Bus::write8(u16 a, u8 v) {
    if (inspection_ && inspection_->traceWrites()) inspection_->onMemoryWrite(a, v);

    if (a >= 0x8000 && a <= 0x83FF) {
        video_ram_[a - 0x8000] = v;
        if (video_) video_->markDirty();
        return;
    }
    if (a >= 0x8400 && a <= 0x87FF) {
        color_ram_[a - 0x8400] = v;
        if (video_) video_->markDirty();
        return;
    }
    if (a >= 0x8800 && a <= 0x8FEF) {
        work_ram_[a - 0x8800] = v;
        return;
    }
    if (a >= 0x8FF0 && a <= 0x8FFF) {
        sprite_ram_[a - 0x8FF0] = v;
        if (video_) video_->markDirty();
        return;
    }
    if (a >= 0x9000 && a <= 0x901F) {
        if (audio_) audio_->writeRegister(static_cast<u8>(a - 0x9000), v);
        return;
    }
    if (a >= 0x9020 && a <= 0x902F) {
        sprite_coords_[a - 0x9020] = v;
        if (video_) video_->markDirty();
        return;
    }
    if (a >= 0x9040 && a <= 0x9047) {
        const int bit = static_cast<int>(a - 0x9040);
        const u8 previous = output_latch_[static_cast<std::size_t>(bit)];
        const u8 level = static_cast<u8>(v & 1);
        output_latch_[static_cast<std::size_t>(bit)] = level;
        switch (bit) {
            case 0:
                irq_enable_ = level != 0;
                if (!irq_enable_ && cpu_) cpu_->clearIrq();
                break;
            case 1:
                sound_enable_ = level != 0;
                if (audio_) audio_->setEnabled(sound_enable_);
                break;
            case 2:
                palette_bank_ = level != 0;
                if (video_) video_->setPaletteBank(palette_bank_);
                break;
            case 3:
                flip_screen_ = level != 0;
                if (video_) video_->setFlipScreen(flip_screen_);
                break;
            case 4:
            case 5:
                if (previous == 0 && level != 0)
                    ++coin_counter_pulses_[static_cast<std::size_t>(bit - 4)];
                break;
            case 6:
                colortable_bank_ = level != 0;
                if (video_) video_->setColorTableBank(colortable_bank_);
                break;
            case 7:
                gfx_bank_ = level != 0;
                if (video_) video_->setGraphicsBank(gfx_bank_);
                break;
        }
        return;
    }
    if (a == 0x9070) {
        ++watchdog_writes_;
        return;
    }
}

u8 Bus::ioRead(u16 port) {
    const u8 value = 0xFF;
    if (inspection_) inspection_->onIoRead(port, value);
    return value;
}

void Bus::ioWrite(u16 port, u8 value) {
    // Pengo removes Pac-Man's Z80 I/O map entirely. Keep trace visibility for
    // unexpected accesses without emulating a nonexistent vector latch.
    if (inspection_) inspection_->onIoWrite(port, value);
}

u8 Bus::interruptAcknowledge(u8 requestedVector) {
    (void)requestedVector;
    const u8 value = 0xFF; // default Z80 interrupt acknowledge bus value
    if (inspection_) inspection_->onInterruptAcknowledge(value);
    return value;
}

} // namespace board_pengo
