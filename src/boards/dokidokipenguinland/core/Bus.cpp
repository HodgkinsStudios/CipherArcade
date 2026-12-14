#include "Bus.h"
#include "../video/DokiVideo.h"
#include "../audio/DokiAudio.h"
#include "../input/DokiInput.h"
#include "../cpu/Z80.h"

namespace board_dokidokipenguinland {

Bus::Bus() : video_(0), audio_(0), input_(0), cpu_(0) {
    rom_.fill(0xff);
    powerOnReset();
}

void Bus::connect(DokiVideo* video, DokiAudio* audio, DokiInput* input, Z80* cpu) {
    video_ = video;
    audio_ = audio;
    input_ = input;
    cpu_ = cpu;
    syncVdpIrq();
}

void Bus::powerOnReset() {
    ram_.fill(0);
    ppi_a_ = ppi_b_ = ppi_c_ = 0;
    ppi_control_ = 0x9b; // mode 0, A/B/C inputs
    coin_counter_pulses_ = 0;
    if (cpu_) cpu_->clearIrq();
}

void Bus::reset() {
    ppi_a_ = ppi_b_ = ppi_c_ = 0;
    ppi_control_ = 0x9b;
    if (cpu_) cpu_->clearIrq();
}

u8 Bus::read8(u16 address) {
    if (address < 0xc000) return rom_[address];
    if (address >= 0xc000 && address <= 0xc7ff) return ram_[address & 0x03ff];
    return 0xff;
}

void Bus::write8(u16 address, u8 value) {
    if (address >= 0xc000 && address <= 0xc7ff) ram_[address & 0x03ff] = value;
}

u8 Bus::ppiRead(int reg) const {
    if (!input_) return 0xff;
    switch (reg & 3) {
        case 0: return (ppi_control_ & 0x10) ? input_->readP1() : ppi_a_;
        case 1: return (ppi_control_ & 0x02) ? input_->readP2() : ppi_b_;
        case 2: {
            const u8 ext = input_->readDSW();
            u8 v = ppi_c_;
            if (ppi_control_ & 0x01) v = static_cast<u8>((v & 0xf0) | (ext & 0x0f));
            if (ppi_control_ & 0x08) v = static_cast<u8>((v & 0x0f) | (ext & 0xf0));
            return v;
        }
        default: return ppi_control_;
    }
}

void Bus::setPortC(u8 value) {
    // Only an output-configured PC0 can electrically drive the board's ULN2003
    // coin-counter input. The 8255 latch can still change while configured as
    // an input (e.g. via BSR), but that must not create a physical counter edge.
    const bool pc0Output = (ppi_control_ & 0x01) == 0;
    const bool oldCoin = pc0Output && ((ppi_c_ & 1) != 0);
    ppi_c_ = value;
    const bool newCoin = pc0Output && ((ppi_c_ & 1) != 0);
    if (!oldCoin && newCoin) ++coin_counter_pulses_;
}

void Bus::ppiWrite(int reg, u8 value) {
    switch (reg & 3) {
        case 0:
            // Doki uses 8255 mode 0. Writes to an input-configured port do not
            // update its output latch on the real device.
            if ((ppi_control_ & 0x10) == 0) ppi_a_ = value;
            break;
        case 1:
            if ((ppi_control_ & 0x02) == 0) ppi_b_ = value;
            break;
        case 2:
            setPortC(value);
            break;
        case 3:
            if (value & 0x80) {
                ppi_control_ = value;
                // 8255 mode-set clears its output latches.
                ppi_a_ = ppi_b_ = 0;
                setPortC(0);
            } else {
                const int bit = (value >> 1) & 7;
                u8 next = ppi_c_;
                if (value & 1) next |= static_cast<u8>(1u << bit);
                else next &= static_cast<u8>(~(1u << bit));
                setPortC(next);
            }
            break;
    }
}

u8 Bus::ioRead(u16 port) {
    const u8 p = static_cast<u8>(port & 0xff);
    if (p == 0xbe && video_) {
        const u8 v = video_->readData();
        syncVdpIrq();
        return v;
    }
    if (p == 0xbf && video_) {
        const u8 v = video_->readStatus();
        syncVdpIrq();
        return v;
    }
    if (p >= 0xdc && p <= 0xdf) return ppiRead(p - 0xdc);
    return 0xff;
}

void Bus::ioWrite(u16 port, u8 value) {
    const u8 p = static_cast<u8>(port & 0xff);
    if (p == 0x7f) {
        if (audio_) audio_->write(value);
        return;
    }
    if (p == 0xbe) {
        if (video_) video_->writeData(value);
        syncVdpIrq();
        return;
    }
    if (p == 0xbf) {
        if (video_) video_->writeControl(value);
        syncVdpIrq();
        return;
    }
    if (p >= 0xdc && p <= 0xdf) {
        ppiWrite(p - 0xdc, value);
        return;
    }
}

u8 Bus::interruptAcknowledge(u8 requestedVector) {
    (void)requestedVector;
    return 0xff;
}

void Bus::syncVdpIrq() {
    if (!cpu_ || !video_) return;
    if (video_->irqAsserted()) cpu_->requestIrq(0xff);
    else cpu_->clearIrq();
}

} // namespace board_dokidokipenguinland
