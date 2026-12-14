#pragma once

#include "../core/Types.h"
#include <deque>
#include <string>

namespace board_naughtymouse {

class Emulator;

struct TraceEvent {
    enum Type { MemoryRead, MemoryWrite, IoRead, IoWrite, InterruptAcknowledge, Instruction, VblankStart, FrameBoundary, WatchdogReset, ResetEvent, RomLoaded, InputChange };
    Type type;
    u64 sequence;
    u16 address;
    u8 value;
    int cycles;
    u64 machine_cycle;
    std::string text;
};

class InspectionHub {
public:
    InspectionHub();

    void attach(Emulator* emulator);
    void clear();

    void onMemoryRead(u16 address, u8 value);
    void onMemoryWrite(u16 address, u8 value);
    void onIoRead(u16 port, u8 value);
    void onIoWrite(u16 port, u8 value);
    void onInterruptAcknowledge(u8 vector);
    void onInstruction(u16 pc, u8 opcode, int cycles);
    void onVblankStart();
    void onFrame();
    void onWatchdogReset();
    void onReset();
    void onRomLoaded(const std::string& path);
    void onInputChange(int control, bool pressed);

    void setTraceReads(bool enabled) { trace_reads_ = enabled; }
    void setTraceWrites(bool enabled) { trace_writes_ = enabled; }
    void setTraceInstructions(bool enabled) { trace_instructions_ = enabled; }
    bool traceReads() const { return trace_reads_; }
    bool traceWrites() const { return trace_writes_; }
    bool traceInstructions() const { return trace_instructions_; }
    void setTraceLimit(std::size_t limit);
    std::size_t traceLimit() const { return trace_limit_; }

    const std::deque<TraceEvent>& trace() const { return trace_; }
    u64 latestSequence() const { return sequence_; }
    std::string snapshotJson(bool includeMemory) const;
    bool writeSnapshot(const std::string& path, bool includeMemory, std::string& error) const;
    std::string traceJson() const;
    // JSON events strictly newer than afterSequence. Useful for persistent AI clients
    // that consume the bounded trace incrementally without re-reading old events.
    std::string traceSinceJson(u64 afterSequence) const;
    bool writeTrace(const std::string& path, std::string& error) const;

private:
    void push(TraceEvent::Type type, u16 address, u8 value, int cycles, const std::string& text);
    static std::string hex2(u8 value);
    static std::string hex4(u16 value);
    static std::string jsonEscape(const std::string& s);
    static const char* traceTypeName(TraceEvent::Type type);

    Emulator* emulator_;
    bool trace_reads_;
    bool trace_writes_;
    bool trace_instructions_;
    u64 sequence_;
    std::size_t trace_limit_;
    std::deque<TraceEvent> trace_;
};

} // namespace board_naughtymouse
