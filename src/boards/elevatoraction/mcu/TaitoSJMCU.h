// Created by Jacob Hodgkins
#pragma once
#include "M6805.h"
#include <functional>
#include <vector>
namespace board_elevatoraction {
class TaitoSJMCU {
public:
    typedef std::function<u8(u16)> MemRead;
    typedef std::function<void(u16,u8)> MemWrite;
    typedef std::function<void()> MainIrq;
    TaitoSJMCU();
    void configure(const std::vector<u8>& rom,const MemRead& rd,const MemWrite& wr,const MainIrq& irq);
    void reset();
    void softReset();
    int step();
    u8 hostRead(u16 offset);
    void hostWrite(u16 offset,u8 data);
    bool busRequest() const { return bus_request_; }
    void setBusAck(bool acknowledged) { bus_ack_ = acknowledged; }
    bool busAck() const { return bus_ack_; }
    u64 totalCycles() const { return cpu_.totalCycles(); }
    M6805& cpu(){return cpu_;}
private:
    u8 portRead(int p);
    void portWrite(int p,u8 data);
    u8 busValue() const;
    M6805 cpu_;
    MemRead mem_read_; MemWrite mem_write_; MainIrq main_irq_;
    u16 addr_; u8 mcu_data_,host_data_,read_data_,pa_,pb_;
    bool zaccept_,zready_,bus_request_,bus_ack_,reset_;
};
}
