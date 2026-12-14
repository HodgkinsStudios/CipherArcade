// Created by Jacob Hodgkins
// Taito SJ security MCU interface used by Elevator Action.
// Created by Jacob Hodgkins
#include "TaitoSJMCU.h"

namespace board_elevatoraction {

TaitoSJMCU::TaitoSJMCU() {
    cpu_.setPortRead([this](int port) { return portRead(port); });
    cpu_.setPortWrite([this](int port, u8 value) { portWrite(port, value); });
    reset();
}

void TaitoSJMCU::configure(const std::vector<u8>& rom,
                           const MemRead& read,
                           const MemWrite& write,
                           const MainIrq& irq) {
    mem_read_ = read;
    mem_write_ = write;
    main_irq_ = irq;
    cpu_.loadROM(rom);
    reset();
}

void TaitoSJMCU::reset() {
    addr_ = 0xffff;
    mcu_data_ = 0xff;
    host_data_ = 0xff;
    read_data_ = 0xff;
    pa_ = 0xff;
    pb_ = 0xff;
    zaccept_ = true;
    zready_ = false;
    bus_request_ = false;
    bus_ack_ = false;
    reset_ = false;
    cpu_.reset();
}

void TaitoSJMCU::softReset() {
    // The Taito security-interface device only resets its host handshake on a
    // machine soft reset; address/data latches are ordinary external logic and
    // are not power-cleared.  The 68705 child itself receives RESET, preserving
    // internal RAM and its absolute scheduler epoch.
    zaccept_ = true;
    zready_ = false;
    bus_ack_ = false;
    reset_ = false;
    cpu_.setIrq(false);
    cpu_.softReset();

    // A reset 68705 has all DDRs as inputs. BUSRQ is therefore no longer an
    // actively driven low output; model the external pull-up as deasserted.
    bus_request_ = false;
}

int TaitoSJMCU::step() { return cpu_.step(); }

u8 TaitoSJMCU::hostRead(u16 offset) {
    if (offset & 1)
        return static_cast<u8>(0xfc | (zaccept_ ? 0x00 : 0x02) | (zready_ ? 0x00 : 0x01));

    zaccept_ = true;
    return mcu_data_;
}

void TaitoSJMCU::hostWrite(u16 offset, u8 data) {
    if (offset & 1) return; // ZINTRQ jumper path is not used by Elevator Action.
    host_data_ = data;
    if (!reset_) {
        zready_ = true;
        cpu_.setIrq(true);
    }
}

u8 TaitoSJMCU::busValue() const {
    const u8 host = (pb_ & 0x02) ? 0xff : host_data_;
    const u8 read = (bus_ack_ && !(pb_ & 0x20)) ? read_data_ : 0xff;
    return static_cast<u8>(host & pa_ & read);
}

u8 TaitoSJMCU::portRead(int port) {
    if (port == 0) return busValue();
    if (port == 2) {
        return static_cast<u8>((zready_ ? 0x01 : 0x00) |
                               (zaccept_ ? 0x02 : 0x00) |
                               (bus_ack_ ? 0x00 : 0x04) | 0xf8);
    }
    return 0xff;
}

void TaitoSJMCU::portWrite(int port, u8 data) {
    if (port == 0) {
        pa_ = data;
        if (!(pb_ & 0x40)) addr_ = static_cast<u16>((addr_ & 0xff00) | busValue());
        return;
    }
    if (port != 1) return;

    const u8 diff = static_cast<u8>(pb_ ^ data);
    bool increment_address = false;
    const u8 value = busValue();

    // 68INTRQ is deliberately not synthesized here.  The original SJ board
    // combines it through an edge-sensitive logic network with other interrupt
    // sources, and the currently documented reference implementation likewise
    // leaves this path unsupported rather than generating spurious Z80 IRQs.

    // 68LRD: MCU consumed the host byte.
    if ((diff & data) & 0x02) {
        zready_ = false;
        cpu_.setIrq(false);
    }

    // 68LWR: MCU supplied a response byte.
    if ((diff & data) & 0x04) {
        mcu_data_ = value;
        if (!reset_) zaccept_ = false;
    }

    // BUSRQ is active low.
    if (diff & 0x08) bus_request_ = !(data & 0x08);

    // Direct writes into the Z80 address space.
    if (diff & 0x10) {
        if (!(data & 0x10)) {
            if (mem_write_) mem_write_(addr_, value);
        } else if (data & 0x20) {
            increment_address = true;
        }
    }

    // Direct reads from the Z80 address space.
    if (diff & 0x20) {
        if (!(data & 0x20)) {
            read_data_ = mem_read_ ? mem_read_(addr_) : 0xff;
        } else if (data & 0x10) {
            increment_address = true;
        }
    }

    // LAL / UAL address latches and automatic low-byte increment.
    if (!(data & 0x40))
        addr_ = static_cast<u16>((addr_ & 0xff00) | value);
    else if (increment_address)
        addr_ = static_cast<u16>((addr_ & 0xff00) | ((addr_ + 1) & 0x00ff));

    if (!(data & 0x80))
        addr_ = static_cast<u16>((addr_ & 0x00ff) | (static_cast<u16>(value) << 8));

    pb_ = data;
}

} // namespace board_elevatoraction
