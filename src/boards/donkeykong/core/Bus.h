#pragma once
#include "Types.h"
#include "../cpu/Z80Bus.h"
#include "../rom/EmbeddedDonkeyKongROM.h"
#include <array>
namespace board_donkeykong {
class DonkeyKongInput;
class DonkeyKongAudio;
class Bus : public Z80Bus {
public:
    Bus();
    void connect(const EmbeddedDonkeyKongRomSet* rom, DonkeyKongInput* input, DonkeyKongAudio* audio);
    void reset();
    // Hardware watchdog reset: reset board-control devices without treating it
    // like a cabinet power cycle. Work/sprite/video RAM physically persist.
    void resetFromWatchdog();
    u8 read8(u16 address) override;
    void write8(u16 address, u8 value) override;
    u8 ioRead(u16 port) override;
    void ioWrite(u16 port, u8 value) override;

    bool nmiEnabled() const { return nmi_enabled_; }
    int paletteBank() const { return palette_bank_; }
    int spriteBank() const { return sprite_bank_; }
    bool flipScreen() const { return flip_screen_; }
    const std::array<u8,0x400>& videoRam() const { return video_ram_; }
    const std::array<u8,0x400>& spriteRam() const { return sprite_ram_; }
    const std::array<u8,0x0c00>& workRam() const { return work_ram_; }

    // Donkey Kong's 8257 runs from the same 3.072 MHz clock as the Z80.  The
    // controller may advance while the CPU still owns the bus, then raises
    // HRQ/BUSREQ.  Once the Z80 acknowledges the hold, these methods advance
    // the DMA state machine one real controller clock at a time.
    void clockDmaWhileCpuRuns(int cycles);
    void setDmaHoldAcknowledge(bool acknowledged) { dma_hlda_ = acknowledged; }
    void clockDmaHeldCycle();
    bool dmaHoldRequested() const { return dma_hrq_; }
    u64 dmaHoldCycles() const { return dma_hold_cycles_; }
    u64 dmaTransfers() const { return dma_transfers_; }

    // TKG-04 two-board watchdog.  Reading IN2 ($7D00) retriggers it; if the
    // software stops doing so for three seconds the board is reset.
    void clockWatchdog(int cpuClocks);
    bool watchdogFired() const { return watchdog_fired_; }
    void clearWatchdogFired() { watchdog_fired_ = false; }
    u64 watchdogResets() const { return watchdog_resets_; }

private:
    struct DmaChannel {
        u16 address;
        u16 count; // 14-bit terminal count; N means N+1 transfers.
        u8 mode;   // 0 verify, 1 I/O->memory, 2 memory->I/O.
        DmaChannel() : address(0), count(0), mode(0) {}
    };
    enum DmaState { DmaSI, DmaS0, DmaS1, DmaS2, DmaS3, DmaSW, DmaS4 };
    enum DmaTransferMode { DmaVerify=0, DmaWrite=1, DmaRead=2 };

    u8 readDmaRegister(int reg);
    void writeDmaRegister(int reg, u8 value);
    bool selectNextDmaChannel();
    void clockDmaOneCycle();
    void dmaReadPhase();
    void dmaWritePhase();
    void advanceDmaChannel();
    u8 dmaIoRead(int channel) const;
    void dmaIoWrite(int channel, u8 value);
    u8 readMappedForDma(u16 address) const;
    void writeMappedForDma(u16 address,u8 value);

    const EmbeddedDonkeyKongRomSet* rom_;
    DonkeyKongInput* input_;
    DonkeyKongAudio* audio_;
    std::array<u8,0x0c00> work_ram_;
    std::array<u8,0x400> sprite_ram_;
    std::array<u8,0x400> video_ram_;

    std::array<DmaChannel,4> dma_channels_;
    u8 dma_transfer_mode_;
    u8 dma_status_;
    u8 dma_request_;
    u8 dma_latch_;
    u8 dma_temp_;
    bool dma_msb_;
    bool dma_hrq_;
    bool dma_hlda_;
    bool dma_tc_;
    DmaState dma_state_;
    int dma_current_channel_;
    int dma_last_channel_;
    u64 dma_hold_cycles_;
    u64 dma_transfers_;

    u64 watchdog_clocks_;
    u64 watchdog_resets_;
    bool watchdog_fired_;

    bool nmi_enabled_;
    bool flip_screen_;
    int sprite_bank_;
    int palette_bank_;
};
} // namespace board_donkeykong
