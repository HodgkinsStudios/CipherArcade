#pragma once

#include "../core/Types.h"
#include "../cpu/Z80.h"
#include <string>
#include <cstddef>

namespace board_pengo {

class Emulator;

enum class TestControl {
    P1Up, P1Down, P1Left, P1Right, P1Action,
    P2Up, P2Down, P2Left, P2Right, P2Action,
    Coin1, Coin2, Coin3, Start1, Start2,
    Service1, ServiceTest, RackAdvance, CocktailCabinet
};

// Stable automation/AI-facing seam. Tests should use this instead of reaching
// through the frontend so headless, accelerated and deterministic execution all
// observe the same board scheduler.
class TestingAPI {
public:
    TestingAPI();
    void attach(Emulator* emulator);

    bool available() const { return emulator_ != 0; }

    u8 peekMemory(u16 address) const;
    void pokeMemory(u16 address, u8 value);
    int stepInstruction();
    void runFrames(u64 count);

    Z80Registers cpuRegisters() const;
    void setCpuRegisters(const Z80Registers& registers);

    void setControl(TestControl control, bool pressed);
    bool scheduleControlAtCycle(u64 machineCycle, TestControl control, bool pressed);
    bool scheduleControlAfterCycles(u64 deltaCycles, TestControl control, bool pressed);
    void clearScheduledControls();
    // Plain-text deterministic replay: <absolute_machine_cycle> <control> <0|1>.
    // Loading a valid script replaces the current scheduled-input queue.
    bool loadInputScript(const std::string& path, std::string& error);
    void releaseAllControls();
    void setDip1(u8 value);
    void setDip2(u8 value);

    void setInstructionTrace(bool enabled);
    void setMemoryReadTrace(bool enabled);
    void setMemoryWriteTrace(bool enabled);
    void setTraceLimit(std::size_t limit);

    std::string stateJson(bool includeMemory) const;
    bool saveStateJson(const std::string& path, bool includeMemory, std::string& error) const;
    std::string traceJson() const;
    bool saveTraceJson(const std::string& path, std::string& error) const;
    bool saveFramebufferPPM(const std::string& path, std::string& error) const;
    bool saveAudioWav(const std::string& path, std::string& error) const;
    void clearCapturedAudio();
    void clearTrace();

private:
    Emulator* emulator_;
};

} // namespace board_pengo
