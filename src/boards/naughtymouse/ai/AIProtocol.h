#pragma once

#include "../core/Types.h"
#include "../core/Emulator.h"
#include <array>
#include <iosfwd>
#include <map>
#include <string>

namespace board_naughtymouse {

// Persistent, dependency-free AI/research control plane.
// One flat JSON object is read per line and one JSON object is emitted per line.
// The protocol deliberately uses stdin/stdout rather than a network listener so
// automation can sandbox the emulator and never needs GUI/OCR interaction.
class AIProtocol {
public:
    AIProtocol();
    void attach(Emulator* emulator);

    // Runs until EOF or a {"cmd":"quit"} request. Returns process-style status.
    int run(std::istream& input, std::ostream& output, std::ostream& errors);

    // Public for deterministic protocol tests and embedders.
    std::string handleLine(const std::string& line, bool& shouldQuit);

private:
    std::string machineDescriptionJson() const;
    std::string summaryJson() const;
    std::string memoryDeltaJson(bool updateBaseline);
    std::string framebufferJson(bool raw) const;
    std::string screenTilesJson() const;
    std::string audioSinceJson(u64 afterSample, u64& nextSample) const;
    std::string memoryHex(u16 address, std::size_t length) const;
    std::string observeJson(bool includeTrace, bool includeMemoryDelta);
    std::string traceSinceJson(u64 afterSequence) const;
    void captureWritableRamBaseline();
    void resetBaselines();

    static bool extractString(const std::string& line, const std::string& key, std::string& value);
    static bool extractBool(const std::string& line, const std::string& key, bool& value);
    static bool extractU64(const std::string& line, const std::string& key, u64& value);
    static bool extractOptionalId(const std::string& line, std::string& id);
    static std::string jsonEscape(const std::string& value);
    static std::string compactJson(const std::string& value);
    static std::string hex2(u8 value);
    static std::string hex4(u16 value);
    static bool parseControl(const std::string& name, int& control);

    std::string okResponse(const std::string& id, const std::string& fields) const;
    std::string errorResponse(const std::string& id, const std::string& code, const std::string& message) const;

    Emulator* emulator_;
    std::array<u8, 0x1000> writable_ram_baseline_;
    bool have_writable_ram_baseline_;
    u64 last_observed_trace_sequence_;
    u64 last_audio_sample_cursor_;
    std::map<std::string, EmulatorStateSnapshot> checkpoints_;
};

} // namespace board_naughtymouse
