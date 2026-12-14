#include "../core/src/boards/pacman/core/Emulator.h"
#include "../core/src/boards/pacman/core/Timing.h"
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <set>
#include <string>

using namespace pacman_core;

namespace {

bool expect(bool condition, const std::string& message) {
    if (!condition) std::cerr << "FAIL: " << message << "\n";
    return condition;
}

template <typename Container>
std::size_t nonZero(const Container& values) {
    return static_cast<std::size_t>(std::count_if(values.begin(), values.end(),
        [](u8 value) { return value != 0; }));
}

u64 framebufferRgbFnv1a(const std::vector<u32>& fb) {
    u64 h = 1469598103934665603ULL;
    const u64 prime = 1099511628211ULL;
    for (std::size_t i = 0; i < fb.size(); ++i) {
        const u8 rgb[3] = {
            static_cast<u8>((fb[i] >> 16) & 0xFF),
            static_cast<u8>((fb[i] >> 8) & 0xFF),
            static_cast<u8>(fb[i] & 0xFF)
        };
        for (int c = 0; c < 3; ++c) { h ^= rgb[c]; h *= prime; }
    }
    return h;
}

std::size_t framebufferNonBlack(const std::vector<u32>& fb) {
    return static_cast<std::size_t>(std::count_if(fb.begin(), fb.end(), [](u32 p) {
        return (p & 0x00FFFFFFu) != 0;
    }));
}

std::size_t framebufferUniqueRgb(const std::vector<u32>& fb) {
    std::set<u32> colors;
    for (std::size_t i = 0; i < fb.size(); ++i) colors.insert(fb[i] & 0x00FFFFFFu);
    return colors.size();
}

} // namespace

int main(int argc, char** argv) {
    if (argc != 2) {
        std::cerr << "Usage: PacmanBootSmoke /path/to/pacman.zip\n";
        return EXIT_FAILURE;
    }

    bool ok = true;
    Emulator emulator;
    std::string error;
    if (!emulator.loadRomSet(argv[1], error)) {
        std::cerr << "FAIL: ROM load: " << error << "\n";
        return EXIT_FAILURE;
    }

    ok &= expect(emulator.romSet().validateCanonicalPacman(error),
                 "canonical Pac-Man ROM sizes and CRC32 values validate");
    ok &= expect(emulator.bus().peek8(0x0000) == emulator.bus().peek8(0x8000),
                 "program ROM A15 mirror is visible");
    ok &= expect(emulator.bus().peek8(0x4800) == 0xBF && emulator.bus().peek8(0xE800) == 0xBF,
                 "unconnected 0x4800 read region and mirror return 0xBF");

    emulator.runFrames(2);
    const Z80Registers boot = emulator.cpu().registers();
    ok &= expect(boot.i == 0x3F, "Pac-Man startup programs I=$3F");
    ok &= expect(boot.interrupt_mode == 2, "Pac-Man startup selects IM2");
    ok &= expect(emulator.bus().interruptVector() == 0xFA, "Pac-Man startup latches IRQ vector $FA");
    ok &= expect(emulator.bus().irqEnabled(), "Pac-Man startup enables VBLANK IRQ");
    ok &= expect(emulator.bus().watchdogWrites() > 0, "Pac-Man startup services watchdog");

    // The original ROM spends several seconds in startup/POST.  Running only
    // 120 frames is not enough to prove a successful boot.  Frame 780 is a
    // deterministic point in the colored CHARACTER/NICKNAME attract sequence.
    emulator.runFrames(778);
    ok &= expect(emulator.frameCounter() == 780, "780 scheduled frames complete");
    ok &= expect(emulator.watchdogResetCount() == 0, "healthy Pac-Man execution avoids watchdog reset");
    ok &= expect(emulator.watchdogAgeVblanks() < static_cast<u32>(PacmanTiming::WatchdogVblanks),
                 "watchdog age remains below reset threshold");

    const u64 idealCycles = 780ULL * PacmanTiming::CpuCyclesPerFrame;
    const u64 actualCycles = emulator.machineCycle();
    const u64 overshoot = actualCycles >= idealCycles ? actualCycles - idealCycles : idealCycles - actualCycles;
    ok &= expect(overshoot <= 32, "runFrames returns within one instruction of the exact frame epoch");
    ok &= expect(emulator.nextFrameCycle() == 781ULL * PacmanTiming::CpuCyclesPerFrame,
                 "frame boundary itself is scheduled on the exact hardware epoch");
    ok &= expect(emulator.nextVblankCycle() == 780ULL * PacmanTiming::CpuCyclesPerFrame + PacmanTiming::VblankStartCpuCycle,
                 "VBLANK boundary itself is scheduled on the exact hardware epoch");
    ok &= expect(emulator.cpu().timingOverruns() == 0,
                 "Pac-Man execution produces no Z80 declared-timing overruns");

    ok &= expect(nonZero(emulator.bus().videoRam()) > 0, "game initializes video RAM");
    ok &= expect(nonZero(emulator.bus().colorRam()) > 0, "game initializes color RAM");
    ok &= expect(nonZero(emulator.bus().workRam()) > 0, "game initializes work RAM");
    const u64 instructionsAtAttract = emulator.cpu().instructionsExecuted();
    ok &= expect(instructionsAtAttract > 5000000, "substantial ROM execution occurred");
    ok &= expect(framebufferUniqueRgb(emulator.video().framebuffer()) >= 5,
                 "attract framebuffer contains multiple PROM-derived colors");
    ok &= expect(framebufferNonBlack(emulator.video().framebuffer()) > 1500,
                 "attract framebuffer contains substantial rendered content");
    const u64 attractHash = framebufferRgbFnv1a(emulator.video().framebuffer());
    if (attractHash != 0xB3BA7BC9963807BAULL) {
        std::cerr << "INFO: frame780 hash after scanline timing = 0x" << std::hex << std::uppercase << attractHash << std::dec << "\n";
    }
    ok &= expect(attractHash == 0xB3BA7BC9963807BAULL,
                 "deterministic frame 780 attract framebuffer signature matches baseline");

    // Exercise real input->CPU->board->sound flow instead of only testing the
    // WSG in isolation.  Coin and Start must trigger non-zero WSG programming
    // and produce actual signed samples during the game-ready sequence.
    emulator.audio().clearSamples();
    const u64 writesBeforeInput = emulator.audio().registerWrites();
    emulator.testing().setControl(TestControl::Coin1, true);
    emulator.runFrames(3);
    emulator.testing().setControl(TestControl::Coin1, false);
    emulator.runFrames(10);
    ok &= expect(emulator.bus().coinCounterPulses() == 1, "coin input produces one hardware coin-counter pulse");

    emulator.testing().setControl(TestControl::Start1, true);
    emulator.runFrames(3);
    emulator.testing().setControl(TestControl::Start1, false);
    emulator.runFrames(120);

    const std::vector<s16>& samples = emulator.audio().pendingSamples();
    const std::size_t nonZeroSamples = static_cast<std::size_t>(std::count_if(samples.begin(), samples.end(),
        [](s16 v) { return v != 0; }));
    ok &= expect(emulator.audio().registerWrites() > writesBeforeInput,
                 "gameplay transition writes WSG registers");
    ok &= expect(emulator.audio().nonZeroRegisterWrites() > 0,
                 "gameplay transition writes non-zero WSG values");
    ok &= expect(nonZeroSamples > 1000, "WSG produces non-zero gameplay audio samples");
    ok &= expect(emulator.bus().soundEnabled(), "game enables the Namco WSG output latch");

    // Soft reset is a CPU/latch reset, not a crystal/video power cycle. Static
    // RAM, physical switches, WSG state and the free-running raster timeline
    // survive while CPU state and LS259 outputs return to reset levels.
    emulator.testing().pokeMemory(0x4C80, 0x5A);
    emulator.testing().setDip1(0x49);
    emulator.testing().setControl(TestControl::P1Left, true);
    const u64 frameBeforeSoftReset = emulator.frameCounter();
    const u64 machineBeforeSoftReset = emulator.machineCycle();
    const std::array<u8,0x20> soundRegsBeforeReset = emulator.audio().registers();
    const u64 softResetsBefore = emulator.softResetCount();
    emulator.reset();
    ok &= expect(emulator.bus().peek8(0x4C80) == 0x5A, "soft reset preserves static RAM contents");
    ok &= expect(emulator.input().readDSW1() == 0x49, "soft reset preserves physical DIP configuration");
    ok &= expect(emulator.input().state().p1_left, "soft reset does not release a physically held input switch");
    ok &= expect(emulator.frameCounter() == frameBeforeSoftReset && emulator.machineCycle() == machineBeforeSoftReset,
                 "soft reset does not rewind the free-running raster/board clock");
    ok &= expect(emulator.resetEpochCycle() == machineBeforeSoftReset && emulator.cyclesSinceReset() == 0,
                 "soft reset establishes a new CPU reset epoch on the monotonic machine clock");
    ok &= expect(emulator.cpu().registers().pc == 0x0000, "soft reset restarts the Z80 at address 0000");
    ok &= expect(!emulator.bus().irqEnabled() && !emulator.bus().soundEnabled(),
                 "soft reset clears board output latches");
    ok &= expect(emulator.audio().registers() == soundRegsBeforeReset,
                 "soft reset preserves external WSG register state while disabling its output latch");
    ok &= expect(emulator.softResetCount() == softResetsBefore + 1, "soft reset count increments exactly once");
    emulator.testing().setControl(TestControl::P1Left, false);

    // Cycle-scheduled electrical inputs are a first-class AI/replay path.
    // They must fire at the requested board T-state even when that timestamp
    // falls inside a CPU M-cycle.
    emulator.testing().clearTrace();
    const u64 inputBaseCycle = emulator.machineCycle();
    ok &= expect(emulator.testing().scheduleControlAtCycle(inputBaseCycle + 2, TestControl::P1Right, true),
                 "future input press can be scheduled at an exact machine T-state");
    ok &= expect(emulator.testing().scheduleControlAtCycle(inputBaseCycle + 6, TestControl::P1Right, false),
                 "future input release can be scheduled at an exact machine T-state");
    for (int i = 0; i < 4 && emulator.machineCycle() < inputBaseCycle + 6; ++i)
        emulator.testing().stepInstruction();
    ok &= expect(!emulator.input().state().p1_right && emulator.scheduledControlCount() == 0,
                 "scheduled press/release pair is fully consumed");
    u64 observedPressCycle = ~u64(0), observedReleaseCycle = ~u64(0);
    const std::deque<TraceEvent>& inputTrace = emulator.inspection().trace();
    for (std::size_t i = 0; i < inputTrace.size(); ++i) {
        if (inputTrace[i].type != TraceEvent::InputChange) continue;
        if (inputTrace[i].value) observedPressCycle = inputTrace[i].machine_cycle;
        else observedReleaseCycle = inputTrace[i].machine_cycle;
    }
    if (!(observedPressCycle == inputBaseCycle + 2 && observedReleaseCycle == inputBaseCycle + 6))
        std::cerr << "INFO: inputBase=" << inputBaseCycle << " press=" << observedPressCycle << " release=" << observedReleaseCycle << " now=" << emulator.machineCycle() << "\n";
    ok &= expect(observedPressCycle == inputBaseCycle + 2 && observedReleaseCycle == inputBaseCycle + 6,
                 "scheduled input transitions are timestamped exactly inside CPU timing chunks");

    // Verify that AI-style single-instruction stepping advances the same board
    // scheduler rather than bypassing VBLANK/frame/audio timing.
    const u64 targetSteppedFrame = emulator.frameCounter() + 1;
    const u64 samplesBeforeStepping = emulator.audio().samplesGenerated();
    u64 stepCount = 0;
    while (emulator.frameCounter() < targetSteppedFrame && stepCount < 100000) {
        if (emulator.testing().stepInstruction() <= 0) break;
        ++stepCount;
    }
    ok &= expect(emulator.frameCounter() == targetSteppedFrame,
                 "single-instruction testing path crosses the next physical video frame");
    ok &= expect(emulator.audio().samplesGenerated() > samplesBeforeStepping,
                 "single-instruction testing path advances the audio clock");

    // Force the CPU into a tight work-RAM loop that never kicks the watchdog.
    // Sixteen VBLANKs must cause a board reset, after which normal ROM startup
    // resumes. This also exercises runFrame() across a reset epoch.
    emulator.testing().pokeMemory(0x4C00, 0x18); // JR -2
    emulator.testing().pokeMemory(0x4C01, 0xFE);
    Z80Registers forced = emulator.cpu().registers();
    forced.pc = 0x4C00;
    forced.iff1 = false;
    forced.iff2 = false;
    emulator.testing().setCpuRegisters(forced);
    const u64 resetsBeforeForcedLoop = emulator.watchdogResetCount();
    const u64 machineBeforeWatchdogRun = emulator.machineCycle();
    const u64 frameBeforeWatchdogRun = emulator.frameCounter();
    emulator.runFrames(20);
    ok &= expect(emulator.watchdogResetCount() == resetsBeforeForcedLoop + 1,
                 "16-VBLANK watchdog resets a CPU that stops servicing it");
    ok &= expect(emulator.machineCycle() > machineBeforeWatchdogRun && emulator.frameCounter() == frameBeforeWatchdogRun + 20,
                 "watchdog reset does not rewind board time or lose scheduled frames");
    ok &= expect(emulator.cpu().registers().pc < 0x4000,
                 "watchdog reset returns execution to program ROM startup");

    if (!ok) return EXIT_FAILURE;
    std::cout << "Pac-Man full-system integration smoke test: PASS\n"
              << "  attract_frame=780\n"
              << "  attract_hash=B3BA7BC9963807BA\n"
              << "  machine_cycles_at_attract=" << actualCycles << "\n"
              << "  instructions_at_attract=" << instructionsAtAttract << "\n"
              << "  watchdog_writes=" << emulator.bus().watchdogWrites() << "\n"
              << "  gameplay_audio_nonzero_samples=" << nonZeroSamples << "\n"
              << "  ai_step_instructions_to_frame1=" << stepCount << "\n";
    return EXIT_SUCCESS;
}
