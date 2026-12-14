#pragma once
// Created by Jacob Hodgkins
#include "Types.h"
#include "../cpu/Z80Bus.h"
#include "../rom/EmbeddedDonkeyKong3ROM.h"
#include <array>
namespace board_donkeykong3 {
class DonkeyKongInput;
class DonkeyKong3Audio;

class Bus : public Z80Bus {
public:
    Bus();
    void connect(const EmbeddedDonkeyKong3RomSet* rom, DonkeyKongInput* input, DonkeyKong3Audio* audio);
    void reset();

    u8 read8(u16 address) override;
    void write8(u16 address, u8 value) override;
    u8 ioRead(u16 port) override;
    void ioWrite(u16 port, u8 value) override;

    bool nmiEnabled() const { return nmi_enabled_; }
    int paletteBank() const { return palette_bank_; }
    int spriteBank() const { return sprite_bank_; }
    int gfxBank() const { return gfx_bank_; }
    bool flipScreen() const { return flip_screen_; }
    const std::array<u8,0x400>& videoRam() const { return video_ram_; }
    const std::array<u8,0x400>& spriteRam() const { return sprite_ram_; }
    const std::array<u8,0x1000>& workRam() const { return work_ram_; }

    // Z8410 DMA runs at 3.072 MHz while the DK3 Z80 runs at 4 MHz.
    void clockDmaWhileCpuRuns(int mainCpuTStates);
    void setDmaBusAcknowledge(bool state) { dma_busack_ = state; }
    void clockDmaHeldMainCpuCycle();
    bool dmaHoldRequested() const { return dma_busreq_; }
    u64 dmaHoldCycles() const { return dma_hold_main_cycles_; }
    u64 dmaTransfers() const { return dma_transfers_; }
    u64 dmaClocks() const { return dma_clocks_; }
    bool dmaReady() const { return dma_ready_input_; }

private:
    enum DmaState { DmaIdle, DmaWaitReady, DmaRequestBus, DmaWaitBusAck, DmaSourceWait, DmaDestWait };
    enum FollowReg {
        FollowAAddrLo, FollowAAddrHi, FollowBlockLo, FollowBlockHi,
        FollowATiming, FollowBTiming, FollowBAddrLo, FollowBAddrHi,
        FollowInterruptControl, FollowPulseControl, FollowInterruptVector,
        FollowMask, FollowMatch, FollowReadMask
    };

    void dmaReset();
    void dmaWrite(u8 value);
    u8 dmaRead();
    void dmaClock();
    void dmaEnable();
    void dmaDisable();
    bool dmaIsReady() const;
    void dmaLoad();
    void dmaQueue(FollowReg r);
    void dmaWriteFollow(FollowReg r,u8 v);
    void dmaBeginSourceWait();
    void dmaDoRead();
    void dmaDoWrite();
    void dmaFinishBlock();
    void dmaSetupNextRead(int rr);
    void dmaResetRegisterColumn();
    int sourceTimingClocks() const;
    int destTimingClocks() const;
    u8 readMappedForDma(u16 address) const;
    void writeMappedForDma(u16 address,u8 value);

    const EmbeddedDonkeyKong3RomSet* rom_;
    DonkeyKongInput* input_;
    DonkeyKong3Audio* audio_;
    std::array<u8,0x1000> work_ram_;
    std::array<u8,0x400> sprite_ram_;
    std::array<u8,0x400> video_ram_;

    bool nmi_enabled_;
    bool flip_screen_;
    int sprite_bank_;
    int palette_bank_;
    int gfx_bank_;

    // Minimal-but-register-accurate Z8410 state needed by the original DK3 ROM.
    u8 wr0_,wr1_,wr2_,wr3_,wr4_,wr5_,wr6_;
    u16 port_a_base_,port_b_base_,block_len_;
    u16 port_a_,port_b_,byte_counter_;
    u8 timing_a_,timing_b_,mask_,match_,interrupt_control_,pulse_control_,interrupt_vector_,read_mask_;
    u8 dma_read_current_, dma_reset_pointer_;
    std::array<FollowReg,8> follow_;
    int follow_count_,follow_index_;
    DmaState dma_state_;
    int dma_wait_clocks_;
    bool dma_ready_input_;
    bool dma_force_ready_;
    bool dma_busreq_;
    bool dma_busack_;
    u8 dma_latch_;
    u8 dma_status_;
    u64 dma_phase_;
    u64 dma_hold_main_cycles_;
    u64 dma_transfers_;
    u64 dma_clocks_;
};
} // namespace board_donkeykong3
