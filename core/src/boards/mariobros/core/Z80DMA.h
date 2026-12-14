#pragma once
#include "Types.h"
#include <array>
namespace board_mariobros {
class Bus;
class Z80DMA {
public:
    Z80DMA();
    void reset();
    void setReady(bool level);
    u8 readPort();
    void writePort(u8 data);
    bool busRequest() const;
    int stepByte(Bus& bus);
    u64 bytesTransferred() const { return total_bytes_; }
private:
    enum { REG_STRIDE = 8, REGCOUNT = 7 * REG_STRIDE };
    std::array<u8, REGCOUNT> reg_;
    std::array<int, 8> follow_;
    int num_follow_, cur_follow_;
    u8 status_, read_mask_;
    int read_index_;
    bool enabled_, ready_level_, force_ready_;
    u16 address_a_, address_b_, count_, byte_counter_;
    u64 total_bytes_;

    u8& wr(int n) { return reg_[n * REG_STRIDE]; }
    const u8& wr(int n) const { return reg_[n * REG_STRIDE]; }
    u8& r(int group, int sub) { return reg_[group * REG_STRIDE + sub]; }
    const u8& r(int group, int sub) const { return reg_[group * REG_STRIDE + sub]; }
    void queue(int group, int sub);
    void load();
    bool isReady() const;
    void finishBlock();
    void setupReadIndex(int start);
};
}
