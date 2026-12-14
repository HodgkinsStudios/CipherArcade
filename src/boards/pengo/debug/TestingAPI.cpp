#include "TestingAPI.h"
#include "../core/Emulator.h"
#include <cstring>
#include <fstream>
#include <vector>
#include <sstream>
#include <algorithm>
#include <cctype>
#include "../core/Timing.h"

namespace board_pengo {

TestingAPI::TestingAPI() : emulator_(0) {}
void TestingAPI::attach(Emulator* emulator) { emulator_ = emulator; }

u8 TestingAPI::peekMemory(u16 address) const {
    return emulator_ ? emulator_->bus().peek8(address) : 0xFF;
}

void TestingAPI::pokeMemory(u16 address, u8 value) {
    if (emulator_) emulator_->bus().write8(address, value);
}

int TestingAPI::stepInstruction() { return emulator_ ? emulator_->stepInstruction() : 0; }
void TestingAPI::runFrames(u64 count) { if (emulator_) emulator_->runFrames(count); }

Z80Registers TestingAPI::cpuRegisters() const {
    Z80Registers r;
    std::memset(&r, 0, sizeof(r));
    if (emulator_) r = emulator_->cpu().registers();
    return r;
}

void TestingAPI::setCpuRegisters(const Z80Registers& registers) {
    if (emulator_) emulator_->cpu().registersMutable() = registers;
}

void TestingAPI::setControl(TestControl c, bool pressed) {
    if (!emulator_) return;
    InputState& s = emulator_->input().state();
    bool* target = 0;
    switch (c) {
        case TestControl::P1Up: target = &s.p1_up; break;
        case TestControl::P1Down: target = &s.p1_down; break;
        case TestControl::P1Left: target = &s.p1_left; break;
        case TestControl::P1Right: target = &s.p1_right; break;
        case TestControl::P1Action: target = &s.p1_action; break;
        case TestControl::P2Up: target = &s.p2_up; break;
        case TestControl::P2Down: target = &s.p2_down; break;
        case TestControl::P2Left: target = &s.p2_left; break;
        case TestControl::P2Right: target = &s.p2_right; break;
        case TestControl::P2Action: target = &s.p2_action; break;
        case TestControl::Coin1: target = &s.coin1; break;
        case TestControl::Coin2: target = &s.coin2; break;
        case TestControl::Coin3: target = &s.coin3; break;
        case TestControl::Start1: target = &s.start1; break;
        case TestControl::Start2: target = &s.start2; break;
        case TestControl::Service1: target = &s.service1; break;
        case TestControl::ServiceTest: target = &s.service_test; break;
        case TestControl::RackAdvance: target = &s.rack_advance; break;
        case TestControl::CocktailCabinet: target = &s.cocktail_cabinet; break;
    }
    if (target && *target != pressed) {
        *target = pressed;
        emulator_->inspection().onInputChange(static_cast<int>(c), pressed);
    }
}

bool TestingAPI::scheduleControlAtCycle(u64 machineCycle, TestControl control, bool pressed) {
    return emulator_ ? emulator_->scheduleControlAtCycle(machineCycle, control, pressed) : false;
}

bool TestingAPI::scheduleControlAfterCycles(u64 deltaCycles, TestControl control, bool pressed) {
    return emulator_ ? emulator_->scheduleControlAfterCycles(deltaCycles, control, pressed) : false;
}

void TestingAPI::clearScheduledControls() { if (emulator_) emulator_->clearScheduledControls(); }

namespace {
bool parseControlName(const std::string& input, TestControl& out) {
    std::string n;
    for (std::size_t i = 0; i < input.size(); ++i)
        n += static_cast<char>(std::tolower(static_cast<unsigned char>(input[i])));
    if (n == "p1up") out = TestControl::P1Up;
    else if (n == "p1down") out = TestControl::P1Down;
    else if (n == "p1left") out = TestControl::P1Left;
    else if (n == "p1right") out = TestControl::P1Right;
    else if (n == "p1action" || n == "p1button") out = TestControl::P1Action;
    else if (n == "p2up") out = TestControl::P2Up;
    else if (n == "p2down") out = TestControl::P2Down;
    else if (n == "p2left") out = TestControl::P2Left;
    else if (n == "p2right") out = TestControl::P2Right;
    else if (n == "p2action" || n == "p2button") out = TestControl::P2Action;
    else if (n == "coin1") out = TestControl::Coin1;
    else if (n == "coin2") out = TestControl::Coin2;
    else if (n == "coin3") out = TestControl::Coin3;
    else if (n == "start1") out = TestControl::Start1;
    else if (n == "start2") out = TestControl::Start2;
    else if (n == "service1") out = TestControl::Service1;
    else if (n == "servicetest") out = TestControl::ServiceTest;
    else if (n == "rackadvance") out = TestControl::RackAdvance;
    else if (n == "cocktailcabinet") out = TestControl::CocktailCabinet;
    else return false;
    return true;
}
}

bool TestingAPI::loadInputScript(const std::string& path, std::string& error) {
    if (!emulator_) { error = "Testing API is not attached to an emulator."; return false; }
    std::ifstream in(path.c_str());
    if (!in) { error = "Unable to open input replay script."; return false; }

    struct ParsedEvent { u64 cycle; TestControl control; bool pressed; };
    std::vector<ParsedEvent> events;
    std::string line;
    std::size_t lineNumber = 0;
    while (std::getline(in, line)) {
        ++lineNumber;
        const std::size_t comment = line.find('#');
        if (comment != std::string::npos) line.erase(comment);
        std::istringstream row(line);
        u64 cycle = 0;
        std::string controlName, state;
        if (!(row >> cycle)) continue;
        if (!(row >> controlName >> state)) {
            error = "Input script line " + std::to_string(lineNumber) + " must be: <machine_cycle> <control> <0|1>.";
            return false;
        }
        std::string extra;
        if (row >> extra) {
            error = "Input script line " + std::to_string(lineNumber) + " has unexpected trailing data.";
            return false;
        }
        TestControl control;
        if (!parseControlName(controlName, control)) {
            error = "Input script line " + std::to_string(lineNumber) + " has unknown control '" + controlName + "'.";
            return false;
        }
        std::string st;
        for (std::size_t i=0;i<state.size();++i) st += static_cast<char>(std::tolower(static_cast<unsigned char>(state[i])));
        bool pressed = false;
        if (st == "1" || st == "down" || st == "press" || st == "pressed") pressed = true;
        else if (st == "0" || st == "up" || st == "release" || st == "released") pressed = false;
        else {
            error = "Input script line " + std::to_string(lineNumber) + " has invalid state '" + state + "'.";
            return false;
        }
        if (cycle < emulator_->machineCycle()) {
            error = "Input script line " + std::to_string(lineNumber) + " schedules an event before the current machine cycle.";
            return false;
        }
        ParsedEvent e = {cycle, control, pressed};
        events.push_back(e);
    }

    emulator_->clearScheduledControls();
    for (std::size_t i = 0; i < events.size(); ++i) {
        if (!emulator_->scheduleControlAtCycle(events[i].cycle, events[i].control, events[i].pressed)) {
            error = "Unable to install a parsed input event.";
            emulator_->clearScheduledControls();
            return false;
        }
    }
    return true;
}

void TestingAPI::releaseAllControls() {
    if (!emulator_) return;
    const TestControl controls[] = {
        TestControl::P1Up, TestControl::P1Down, TestControl::P1Left, TestControl::P1Right, TestControl::P1Action,
        TestControl::P2Up, TestControl::P2Down, TestControl::P2Left, TestControl::P2Right, TestControl::P2Action,
        TestControl::Coin1, TestControl::Coin2, TestControl::Coin3, TestControl::Start1, TestControl::Start2,
        TestControl::Service1, TestControl::ServiceTest
    };
    for (std::size_t i = 0; i < sizeof(controls)/sizeof(controls[0]); ++i) setControl(controls[i], false);
}

void TestingAPI::setDip1(u8 value) { if (emulator_) emulator_->input().setDSW1(value); }
void TestingAPI::setDip2(u8 value) { if (emulator_) emulator_->input().setDSW2(value); }

void TestingAPI::setInstructionTrace(bool enabled) { if (emulator_) emulator_->inspection().setTraceInstructions(enabled); }
void TestingAPI::setMemoryReadTrace(bool enabled) { if (emulator_) emulator_->inspection().setTraceReads(enabled); }
void TestingAPI::setMemoryWriteTrace(bool enabled) { if (emulator_) emulator_->inspection().setTraceWrites(enabled); }
void TestingAPI::setTraceLimit(std::size_t limit) { if (emulator_) emulator_->inspection().setTraceLimit(limit); }

std::string TestingAPI::stateJson(bool includeMemory) const {
    return emulator_ ? emulator_->inspection().snapshotJson(includeMemory) : "{}";
}

bool TestingAPI::saveStateJson(const std::string& path, bool includeMemory, std::string& error) const {
    if (!emulator_) { error = "Testing API is not attached to an emulator."; return false; }
    return emulator_->inspection().writeSnapshot(path, includeMemory, error);
}

std::string TestingAPI::traceJson() const {
    return emulator_ ? emulator_->inspection().traceJson() : "{}";
}

bool TestingAPI::saveTraceJson(const std::string& path, std::string& error) const {
    if (!emulator_) { error = "Testing API is not attached to an emulator."; return false; }
    return emulator_->inspection().writeTrace(path, error);
}

bool TestingAPI::saveFramebufferPPM(const std::string& path, std::string& error) const {
    if (!emulator_) { error = "Testing API is not attached to an emulator."; return false; }
    std::ofstream out(path.c_str(), std::ios::binary);
    if (!out) { error = "Unable to open framebuffer export file."; return false; }
    out << "P6\n" << PacmanVideo::NativeWidth << " " << PacmanVideo::NativeHeight << "\n255\n";
    const std::vector<u32>& fb = emulator_->video().framebuffer();
    for (std::size_t i = 0; i < fb.size(); ++i) {
        const char rgb[3] = {
            static_cast<char>((fb[i] >> 16) & 0xFF),
            static_cast<char>((fb[i] >> 8) & 0xFF),
            static_cast<char>(fb[i] & 0xFF)
        };
        out.write(rgb, 3);
    }
    if (!out.good()) { error = "Failed while writing framebuffer export."; return false; }
    return true;
}

bool TestingAPI::saveAudioWav(const std::string& path, std::string& error) const {
    if (!emulator_) { error = "Testing API is not attached to an emulator."; return false; }
    std::ofstream out(path.c_str(), std::ios::binary);
    if (!out) { error = "Unable to open audio export file."; return false; }
    const std::vector<s16>& samples = emulator_->audio().pendingSamples();
    const u32 dataBytes = static_cast<u32>(samples.size() * sizeof(s16));
    const u32 riffSize = 36u + dataBytes;
    const u32 rate = static_cast<u32>(PacmanTiming::AudioSampleRateHz);
    const u32 byteRate = rate * 2u;
    const u16 one = 1, bits = 16, block = 2;
    const auto write16 = [&out](u16 v) { char b[2] = {static_cast<char>(v & 0xff), static_cast<char>((v >> 8) & 0xff)}; out.write(b,2); };
    const auto write32 = [&out](u32 v) { char b[4] = {static_cast<char>(v & 0xff), static_cast<char>((v >> 8) & 0xff), static_cast<char>((v >> 16) & 0xff), static_cast<char>((v >> 24) & 0xff)}; out.write(b,4); };
    out.write("RIFF",4); write32(riffSize); out.write("WAVE",4);
    out.write("fmt ",4); write32(16); write16(one); write16(one); write32(rate); write32(byteRate); write16(block); write16(bits);
    out.write("data",4); write32(dataBytes);
    for (std::size_t i=0;i<samples.size();++i) write16(static_cast<u16>(samples[i]));
    if (!out.good()) { error = "Failed while writing audio export."; return false; }
    return true;
}

void TestingAPI::clearCapturedAudio() { if (emulator_) emulator_->audio().clearSamples(); }

void TestingAPI::clearTrace() {
    if (emulator_) emulator_->inspection().clear();
}

} // namespace board_pengo
