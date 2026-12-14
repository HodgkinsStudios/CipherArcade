#include "SelfTest.h"
#include "../core/Emulator.h"
#include "../core/Timing.h"
#include "../cpu/Z80.h"
#include "../video/ProfessorPacVideo.h"
#include "../audio/AstrocadeAudio.h"
#include "../input/ProfessorPacInput.h"
#include <array>
#include <cstdio>
#include <iostream>
#include <memory>
#include <vector>

namespace board_professorpacman {
namespace {

class FlatBus : public Z80Bus {
public:
    FlatBus() : ack_vector(0xff) { mem.fill(0); io.fill(0xff); }
    u8 read8(u16 a) override { return mem[a]; }
    void write8(u16 a, u8 v) override { mem[a] = v; }
    u8 ioRead(u16 p) override { return io[p & 0xff]; }
    void ioWrite(u16 p, u8 v) override { io[p & 0xff] = v; }
    u8 interruptAcknowledge(u8) override { return ack_vector; }
    std::array<u8, 65536> mem;
    std::array<u8, 256> io;
    u8 ack_vector;
};

struct TestContext {
    explicit TestContext(std::ostream& o) : out(o), passed(0), failed(0) {}
    void check(bool condition, const char* name) {
        if (condition) { ++passed; out << "[PASS] " << name << "\n"; }
        else { ++failed; out << "[FAIL] " << name << "\n"; }
    }
    std::ostream& out;
    int passed;
    int failed;
};

void testZ80(TestContext& t) {
    FlatBus b;
    Z80 z;
    z.connectBus(&b);
    b.mem[0] = 0x3e; b.mem[1] = 0x12; // LD A,12
    b.mem[2] = 0xc6; b.mem[3] = 0x34; // ADD A,34
    b.mem[4] = 0x76;                  // HALT
    t.check(z.step() == 7, "Z80 LD A,n timing");
    t.check(z.step() == 7 && ((z.registers().af >> 8) & 0xff) == 0x46, "Z80 ADD A,n result/timing");
    t.check(z.step() == 4 && z.halted(), "Z80 HALT state/timing");
    t.check(z.timingOverruns() == 0, "Z80 bus-cycle timing has no overruns");

    FlatBus ib;
    Z80 iz;
    iz.connectBus(&ib);
    ib.mem[0] = 0xfb; // EI
    ib.mem[1] = 0x00; // NOP -- must execute before IRQ acceptance
    ib.mem[2] = 0x76;
    iz.registersMutable().interrupt_mode = 1;
    iz.registersMutable().sp = 0xfffe;
    iz.requestIrq(0xff);
    iz.step();
    const bool afterEi = iz.registers().pc == 1;
    iz.step();
    const bool afterDelay = iz.registers().pc == 2;
    iz.step();
    t.check(afterEi && afterDelay && iz.registers().pc == 0x0038,
            "Z80 EI one-instruction interrupt inhibit");

    FlatBus im2b;
    Z80 im2;
    im2.connectBus(&im2b);
    im2b.ack_vector = 0x34;
    im2b.mem[0x1234] = 0x78;
    im2b.mem[0x1235] = 0x56;
    im2.registersMutable().i = 0x12;
    im2.registersMutable().interrupt_mode = 2;
    im2.registersMutable().iff1 = im2.registersMutable().iff2 = true;
    im2.registersMutable().pc = 0x2000;
    im2.registersMutable().sp = 0xfffe;
    im2.requestIrq(0xaa); // acknowledge-time bus value must win over this request value
    const int im2Cycles = im2.step();
    t.check(im2Cycles == 19 && im2.registers().pc == 0x5678 && im2.registers().sp == 0xfffc &&
            im2b.mem[0xfffc] == 0x00 && im2b.mem[0xfffd] == 0x20 && !im2.registers().iff1,
            "Z80 IM2 acknowledge-time vector/table/stack timing");

    FlatBus nmib;
    Z80 nmi;
    nmi.connectBus(&nmib);
    nmi.registersMutable().pc = 0x3456;
    nmi.registersMutable().sp = 0xfffe;
    nmi.registersMutable().iff1 = true;
    nmi.requestNmi();
    const int nmiCycles = nmi.step();
    t.check(nmiCycles == 11 && nmi.registers().pc == 0x0066 && nmi.registers().sp == 0xfffc &&
            nmib.mem[0xfffc] == 0x56 && nmib.mem[0xfffd] == 0x34 &&
            !nmi.registers().iff1 && nmi.registers().iff2,
            "Z80 NMI vector/stack/IFF/timing");

    // Sweep every first-level decode value in the base, CB, ED, DD and FD
    // tables. This is not a replacement for a transistor-level Z80 test ROM,
    // but it catches missing decoder paths and any instruction whose explicit
    // bus cycles exceed the core's own timing contract.
    bool decodeTimingOk = true;
    for (int family = 0; family < 5 && decodeTimingOk; ++family) {
        for (int op = 0; op < 256; ++op) {
            FlatBus db;
            Z80 dz;
            dz.connectBus(&db);
            dz.registersMutable().sp = 0xff00;
            dz.registersMutable().hl = 0x8000;
            dz.registersMutable().ix = 0x8000;
            dz.registersMutable().iy = 0x8000;
            dz.registersMutable().bc = 1;
            dz.registersMutable().de = 0x8100;
            if (family == 0) { db.mem[0] = static_cast<u8>(op); }
            else if (family == 1) { db.mem[0] = 0xcb; db.mem[1] = static_cast<u8>(op); }
            else if (family == 2) { db.mem[0] = 0xed; db.mem[1] = static_cast<u8>(op); }
            else if (family == 3) { db.mem[0] = 0xdd; db.mem[1] = static_cast<u8>(op); }
            else { db.mem[0] = 0xfd; db.mem[1] = static_cast<u8>(op); }
            const int cycles = dz.step();
            if (cycles <= 0 || dz.timingOverruns() != 0) {
                decodeTimingOk = false;
                break;
            }
        }
    }
    t.check(decodeTimingOk, "Z80 base/CB/ED/DD/FD opcode decode timing sweep");
}

void installIdentityColormap(ProfessorPacVideo& v) {
    v.screenControlWrite(3, 0x00);
    v.screenControlWrite(3, 0x11);
    v.screenControlWrite(3, 0x22);
    v.screenControlWrite(3, 0x33);
}

void testVideo(TestContext& t) {
    ProfessorPacVideo v;
    v.reset(true);
    installIdentityColormap(v);
    v.screenControlWrite(5, 0x0f); // normal/full 4-bit plane mask
    v.writeVram(0, 0x1b);          // 00,01,10,11 -> 0,1,2,3 nibbles
    t.check(v.readVram(0) == 0x1b, "16-color VRAM 2bpp->4bpp mapping/readback");

    v.screenControlWrite(5, 0x1f); // XOR
    v.writeVram(0, 0x1b);
    t.check(v.readVram(0) == 0x00, "16-color VRAM XOR write mode");

    v.screenControlWrite(5, 0x0f);
    v.writeVram(0, 0x55);          // old color 1
    v.screenControlWrite(5, 0x2f); // overlay
    v.writeVram(0, 0x00);          // transparent source leaves old pixels
    const bool overlayTransparent = v.readVram(0) == 0x55;
    v.writeVram(0, 0xaa);          // nonzero source replaces old pixels
    t.check(overlayTransparent && v.readVram(0) == 0xaa, "16-color VRAM overlay write mode");

    v.screenControlWrite(5, 0x0f);
    v.writeVram(0, 0x55);
    v.screenControlWrite(5, 0x3f); // underlay
    v.writeVram(0, 0xaa);
    t.check(v.readVram(0) == 0x55, "16-color VRAM underlay write mode");

    // Collision PLA condition: old color 2 plus new color 8 sets intercept bit 0.
    v.screenControlWrite(5, 0x0f);
    installIdentityColormap(v);
    v.writeVram(1, 0xaa);          // old = 2,2,2,2
    v.screenControlWrite(3, 0x18); // source symbol 1 -> color 8; also clears intercept
    v.writeVram(1, 0x55);
    t.check((v.interceptRead() & 0x01) != 0, "screen-RAM collision/intercept PLA behavior");

    v.pageSelectWrite(0x39); // read=1, write=2, visible=3
    t.check(v.readPage() == 1 && v.writePage() == 2 && v.visiblePage() == 3,
            "four-page VRAM read/write/visible selection");

    v.reset(true);
    // Map source symbols to 0,4,8,C so the two selectable 2-bit VRAM read
    // halves have deliberately different values.
    v.screenControlWrite(3, 0x00);
    v.screenControlWrite(3, 0x14);
    v.screenControlWrite(3, 0x28);
    v.screenControlWrite(3, 0x3c);
    v.screenControlWrite(5, 0x0f);
    v.writeVram(2, 0x1b);
    v.screenControlWrite(4, 0x00);
    const bool lowHalf = v.readVram(2) == 0x00;
    v.screenControlWrite(4, 0x10);
    t.check(lowHalf && v.readVram(2) == 0x1b && v.vramControl() == 0x00,
            "screen-RAM low/high 2-bit read-half selection");

    v.reset(true);
    installIdentityColormap(v);
    v.screenControlWrite(5, 0x0f);
    v.writeVram(3, 0xff);
    v.screenControlWrite(5, 0x05); // normal mode, only pixel bitplanes 0 and 2 writable
    v.writeVram(3, 0x00);
    t.check(v.readVram(3) == 0xaa && v.writeMask() == 0x5555,
            "screen-RAM per-bitplane write mask");

    v.screenControlWrite(0, 0x1e); // entry 1 red = 14
    v.screenControlWrite(1, 0x18); // entry 1 green = 8
    v.screenControlWrite(2, 0x11); // entry 1 blue = 1
    t.check(v.paletteEntry(1) == 0x0e81 && v.paletteRgbEntry(1) == 0xffef8810u,
            "Professor Pac-Man 12-bit resistor palette cache values");
}

void testInput(TestContext& t) {
    ProfessorPacInput in;
    t.check(in.readP1() == 0x3f && in.readP2() == 0x77 && in.readP4() == 0x03,
            "Professor Pac-Man input/DIP power-on values");
    in.state().coin1 = true;
    in.state().start1 = true;
    in.state().p1_a = true;
    t.check((in.readP1() & 0x11) == 0x00 && (in.readP2() & 0x10) == 0x00,
            "active-low Coin/Start/Answer A inputs");
}

void testAudio(TestContext& t) {
    AstrocadeAudio a;
    // Make left chip audible and leave right chip completely silent.
    a.writeRegister(0, 0, 0x00);
    a.writeRegister(0, 1, 0xff);
    a.writeRegister(0, 6, 0x0f);
    const int cycles = 100000;
    a.tick(cycles);
    const u64 expected = (static_cast<u64>(cycles) * ProfessorPacTiming::AudioSampleRateHz *
                          ProfessorPacTiming::MasterTicksPerCpuTState) / ProfessorPacTiming::CrystalHz;
    const std::vector<s16>& pcm = a.pendingSamples();
    bool leftNonzero = false, rightZero = true;
    for (std::size_t i = 0; i + 1 < pcm.size(); i += 2) {
        if (pcm[i] != 0) leftNonzero = true;
        if (pcm[i + 1] != 0) rightZero = false;
    }
    t.check(a.samplesGenerated() == expected && pcm.size() == static_cast<std::size_t>(expected) * 2,
            "Astrocade source-clock to 192 kHz rational sampling");
    t.check(leftNonzero && rightZero, "dual Astrocade chips retain left/right stereo routing");

    AstrocadeAudio exact;
    const u8 leftRegs[8]  = {0x3c,0xe1,0x8a,0x57,0x93,0x2f,0xa7,0x5d};
    const u8 rightRegs[8] = {0x81,0x22,0xd4,0xf0,0x41,0x1b,0x5c,0xe3};
    for (int r = 0; r < 8; ++r) {
        exact.writeRegister(0, static_cast<u8>(r), leftRegs[r]);
        exact.writeRegister(1, static_cast<u8>(r), rightRegs[r]);
    }
    exact.tick(2500000); // deliberately exceeds the one-second capture ring
    const std::vector<s16>& wrapped = exact.pendingSamples();
    u64 hash = 1469598103934665603ULL;
    for (std::size_t i = 0; i < wrapped.size(); ++i) {
        const u16 sample = static_cast<u16>(wrapped[i]);
        hash ^= sample & 0xffu; hash *= 1099511628211ULL;
        hash ^= sample >> 8;    hash *= 1099511628211ULL;
    }
    t.check(exact.samplesGenerated() == 268190 && wrapped.size() == 380732 &&
            hash == 0xe026edee095fcd1eULL,
            "Astrocade dual-chip long-run PCM/ring deterministic hash");
}

void testBoard(TestContext& t) {
    Emulator e;
    std::string error;
    t.check(e.loadEmbeddedRomSet(error), "embedded Professor Pac-Man ROM/PLD validation");
    if (!e.romLoaded()) return;

    const std::vector<u8> banks = e.romSet().assembledBanksROM();
    const std::vector<u8> questions = e.romSet().assembledQuestionROM();
    e.bus().ioWrite(0x00f3, 0x20);
    t.check(e.bus().bank4000() == 1 && e.bus().bank8000() == 1 &&
            e.bus().peek8(0x4000) == banks[0x08000] && e.bus().peek8(0x8000) == banks[0x0c000],
            "Super Game Memory bank mapping");

    bool allGameBanks = true;
    for (int bank = 0; bank < 4; ++bank) {
        e.bus().ioWrite(0x00f3, static_cast<u8>(bank << 5));
        if (e.bus().bank4000() != bank || e.bus().bank8000() != bank ||
            e.bus().peek8(0x8000) != banks[0x04000u + static_cast<std::size_t>(bank) * 0x8000u])
            allGameBanks = false;
        if (bank != 0 && e.bus().peek8(0x4000) != banks[static_cast<std::size_t>(bank) * 0x8000u])
            allGameBanks = false;
    }
    t.check(allGameBanks, "all four Super Game Memory read-bank combinations");
    e.bus().ioWrite(0x00f3, 0x80);
    const bool q0 = e.bus().bank4000() == 4 && e.bus().peek8(0x4000) == questions[0];
    e.bus().ioWrite(0x00f3, 0x00a7);
    const bool q39 = e.bus().bank4000() == 43 && e.bus().peek8(0x4000) == questions[39 * 0x4000u];
    e.bus().ioWrite(0x00f3, 0x00a8);
    const bool qGuard = e.bus().bank4000() == 44 && e.bus().peek8(0x4000) == 0xff;
    t.check(q0 && q39 && qGuard, "640 KiB question EPROM bank decode and guard bank");

    // Astrocade SO strobes use the upper Z80 I/O address byte as latch data.
    const u64 kicksBefore = e.bus().watchdogKicks();
    (void)e.bus().ioRead(0x0010);
    (void)e.bus().ioRead(0x0514); // output bits 0 and 2 high
    (void)e.bus().ioRead(0x0514); // no extra coin edge
    (void)e.bus().ioRead(0x0014); // clear outputs
    (void)e.bus().ioRead(0x0114); // second rising coin-0 edge
    (void)e.bus().ioRead(0x5515); // answer lamps 0,2,4,6
    t.check(e.bus().watchdogKicks() == kicksBefore + 1 && e.bus().coinCounter0() == 2 &&
            e.bus().coinCounter1() == 0 && e.bus().outputLatchBit(0) == 1 &&
            e.bus().lampLatchBit(0) == 1 && e.bus().lampLatchBit(2) == 1 &&
            e.bus().lampLatchBit(4) == 1 && e.bus().lampLatchBit(6) == 1,
            "Astrocade SO watchdog/output/lamp latch side effects");

    std::unique_ptr<Emulator> fx(new Emulator());
    std::string fxError;
    const bool fxLoaded = fx->loadEmbeddedRomSet(fxError);
    if (fxLoaded) {
        installIdentityColormap(fx->video());
        fx->video().screenControlWrite(5, 0x0f);
        fx->bus().ioWrite(0x000c, 0x00);
        fx->bus().write8(0x0000, 0x1b);
        t.check(fx->bus().peek8(0x4000) == 0x1b, "Astrocade function generator direct transfer");

        fx->bus().ioWrite(0x000c, 0x01); // two-bit shift
        fx->bus().write8(0x0004, 0x03);
        fx->bus().write8(0x0005, 0x00);
        t.check(fx->bus().peek8(0x4004) == 0x00 && fx->bus().peek8(0x4005) == 0xc0,
                "Astrocade function generator cross-byte shift");

        fx->bus().ioWrite(0x0019, 0x09); // expand color 0=1, color 1=2
        fx->bus().ioWrite(0x000c, 0x08);
        fx->bus().write8(0x0006, 0xa0);
        fx->bus().write8(0x0007, 0x05);
        t.check(fx->bus().peek8(0x4006) == 0x99 && fx->bus().peek8(0x4007) == 0x66,
                "Astrocade function generator 1bpp expansion phase");

        fx->bus().ioWrite(0x000c, 0x04); // rotate: four rows in, four columns out
        fx->bus().write8(0x0008, 0xc0);
        fx->bus().write8(0x0009, 0x80);
        fx->bus().write8(0x000a, 0x40);
        fx->bus().write8(0x000b, 0x00);
        fx->bus().write8(0x000c, 0x00);
        fx->bus().write8(0x000d, 0x00);
        fx->bus().write8(0x000e, 0x00);
        fx->bus().write8(0x000f, 0x00);
        t.check(fx->bus().peek8(0x400c) == 0x1b && fx->bus().peek8(0x400d) == 0x00 &&
                fx->bus().peek8(0x400e) == 0x00 && fx->bus().peek8(0x400f) == 0x00,
                "Astrocade function generator 4x4 rotate phase");

        fx->bus().ioWrite(0x000c, 0x40);
        fx->bus().write8(0x0010, 0x1b);
        t.check(fx->bus().peek8(0x4010) == 0xe4, "Astrocade function generator pixel flop");

        fx->bus().write8(0x4011, 0x55);
        fx->bus().ioWrite(0x000c, 0x10);
        fx->bus().write8(0x0011, 0xaa);
        const u8 orIntercept = fx->bus().ioRead(0x0008);
        const u8 interceptCleared = fx->bus().ioRead(0x0008);
        t.check(fx->bus().peek8(0x4011) == 0xff && orIntercept == 0xff && interceptCleared == 0x00,
                "Astrocade function generator OR/intercept/read-clear");

        fx->bus().write8(0x4012, 0x55);
        fx->bus().ioWrite(0x000c, 0x20);
        fx->bus().write8(0x0012, 0x55);
        t.check(fx->bus().peek8(0x4012) == 0x00 && fx->bus().ioRead(0x0008) == 0xff,
                "Astrocade function generator XOR/intercept");
    } else {
        t.check(false, "Astrocade function generator direct transfer");
        t.check(false, "Astrocade function generator cross-byte shift");
        t.check(false, "Astrocade function generator 1bpp expansion phase");
        t.check(false, "Astrocade function generator 4x4 rotate phase");
        t.check(false, "Astrocade function generator pixel flop");
        t.check(false, "Astrocade function generator OR/intercept/read-clear");
        t.check(false, "Astrocade function generator XOR/intercept");
    }

    e.bus().write8(0xe000, 0x5a);
    const bool protectedBlocked = e.bus().peek8(0xe000) == 0;
    e.bus().ioWrite(0xa55b, 0);
    e.bus().write8(0xe000, 0x5a);
    const bool protectedAccepted = e.bus().peek8(0xe000) == 0x5a;
    (void)e.bus().read8(0xe000); // read clears one-shot write enable
    e.bus().write8(0xe000, 0xa5);
    const bool readClears = e.bus().peek8(0xe000) == 0x5a;
    e.bus().write8(0xe200, 0xa5);
    t.check(protectedBlocked && protectedAccepted && readClears && e.bus().peek8(0xe200) == 0xa5,
            "protected NVRAM one-shot and normal NVRAM mapping");

    const std::string nvramPath = "/tmp/profpac_nvram_selftest.bin";
    std::remove(nvramPath.c_str());
    std::string nvError;
    const bool nvSaved = e.bus().saveNvramFile(nvramPath, nvError);
    std::unique_ptr<Bus> loadedNvram(new Bus());
    const bool nvLoaded = loadedNvram->loadNvramFile(nvramPath, nvError);
    std::remove(nvramPath.c_str());
    t.check(nvSaved && nvLoaded && loadedNvram->peek8(0xe000) == 0x5a &&
            loadedNvram->peek8(0xe200) == 0xa5,
            "2 KiB battery-backed NVRAM file round-trip");

    std::unique_ptr<Bus> battery(new Bus());
    battery->write8(0xe200, 0x7c);
    battery->write8(0xe800, 0x6c);
    battery->powerOnReset();
    t.check(battery->peek8(0xe200) == 0x7c && battery->peek8(0xe800) == 0x00,
            "battery NVRAM survives power cycle while volatile work RAM clears");

    e.bus().write8(0xe800, 0x6c);
    const u64 before = e.cpu().totalCycles();
    e.bus().ioWrite(0x0078, 0x00);
    e.bus().ioWrite(0x0079, 0xe8);
    e.bus().ioWrite(0x007a, 0x04);
    e.bus().ioWrite(0x007b, 0x00);
    e.bus().ioWrite(0x007c, 0xe9);
    e.bus().ioWrite(0x007d, 0x00);
    e.bus().ioWrite(0x007e, 0x00);
    t.check(e.bus().peek8(0xe900) == 0x6c && e.cpu().totalCycles() - before == 4,
            "pattern mover transfer plus four-T-state bus ownership");

    std::unique_ptr<Emulator> pm(new Emulator());
    std::string pmError;
    const bool pmLoaded = pm->loadEmbeddedRomSet(pmError);
    if (pmLoaded) {
        pm->bus().write8(0xe800, 0x12); pm->bus().write8(0xe801, 0x34);
        const u64 p0 = pm->cpu().totalCycles();
        pm->bus().ioWrite(0x0078, 0x00); pm->bus().ioWrite(0x0079, 0xe8);
        pm->bus().ioWrite(0x007a, 0x24); pm->bus().ioWrite(0x007b, 0x00);
        pm->bus().ioWrite(0x007c, 0xea); pm->bus().ioWrite(0x007d, 0x01); pm->bus().ioWrite(0x007e, 0x00);
        t.check(pm->bus().peek8(0xea00) == 0x12 && pm->bus().peek8(0xea01) == 0x34 &&
                pm->cpu().totalCycles() - p0 == 8,
                "pattern mover incrementing two-byte row/timing");

        pm->bus().write8(0xe810, 0x56); pm->bus().write8(0xe811, 0x78);
        const u64 p1 = pm->cpu().totalCycles();
        pm->bus().ioWrite(0x0078, 0x10); pm->bus().ioWrite(0x0079, 0xe8);
        pm->bus().ioWrite(0x007a, 0x26); pm->bus().ioWrite(0x007b, 0x00);
        pm->bus().ioWrite(0x007c, 0xeb); pm->bus().ioWrite(0x007d, 0x03); pm->bus().ioWrite(0x007e, 0x00);
        t.check(pm->bus().peek8(0xeb00) == 0x56 && pm->bus().peek8(0xeb01) == 0x56 &&
                pm->bus().peek8(0xeb02) == 0x78 && pm->bus().peek8(0xeb03) == 0x78 &&
                pm->cpu().totalCycles() - p1 == 16,
                "pattern mover source-expand/repeat mode");

        pm->bus().write8(0xe820, 0x9a); pm->bus().write8(0xe821, 0xbc);
        const u64 p2 = pm->cpu().totalCycles();
        pm->bus().ioWrite(0x0078, 0x20); pm->bus().ioWrite(0x0079, 0xe8);
        pm->bus().ioWrite(0x007a, 0x2c); pm->bus().ioWrite(0x007b, 0x00);
        pm->bus().ioWrite(0x007c, 0xec); pm->bus().ioWrite(0x007d, 0x01); pm->bus().ioWrite(0x007e, 0x00);
        t.check(pm->bus().peek8(0xec00) == 0x9a && pm->bus().peek8(0xec01) == 0x00 &&
                pm->cpu().totalCycles() - p2 == 8,
                "pattern mover flush-last-byte mode");
    } else {
        t.check(false, "pattern mover incrementing two-byte row/timing");
        t.check(false, "pattern mover source-expand/repeat mode");
        t.check(false, "pattern mover flush-last-byte mode");
    }

    // Raster IRQ duration is an electrical board behavior: pulse mode lasts
    // one Z80 T-state, while hold mode remains asserted until VBLANK-end (or
    // an interrupt acknowledge). Exercise both while IFF1 is disabled, plus a
    // pulse that is actually accepted in IM1.
    const u64 irqTrigger = 22ULL * ProfessorPacTiming::MasterTicksPerScanline;
    const u64 frameEdge = static_cast<u64>(ProfessorPacTiming::VerticalTotal) *
                          ProfessorPacTiming::MasterTicksPerScanline;
    std::unique_ptr<Emulator> pulse(new Emulator()); std::string pulseError;
    bool pulseLoaded = pulse->loadEmbeddedRomSet(pulseError);
    bool pulseExpired = false;
    if (pulseLoaded) {
        Z80StateSnapshot st = pulse->cpu().captureState();
        st.halted = true; st.regs.pc = 0x4321; st.regs.iff1 = st.regs.iff2 = false; st.ei_delay = 0;
        pulse->cpu().restoreState(st);
        pulse->bus().ioWrite(0x000d, 0xa5); pulse->bus().ioWrite(0x000f, 0x00); pulse->bus().ioWrite(0x000e, 0x0c);
        while (pulse->masterTicks() < irqTrigger + 64) pulse->stepInstruction();
        pulseExpired = !pulse->cpu().irqPending();
    }
    t.check(pulseLoaded && pulseExpired, "raster IRQ one-T-state pulse expires when masked");

    std::unique_ptr<Emulator> hold(new Emulator()); std::string holdError;
    bool holdLoaded = hold->loadEmbeddedRomSet(holdError);
    bool heldAtMidframe = false, clearedAtVblank = false;
    if (holdLoaded) {
        Z80StateSnapshot st = hold->cpu().captureState();
        st.halted = true; st.regs.pc = 0x4321; st.regs.iff1 = st.regs.iff2 = false; st.ei_delay = 0;
        hold->cpu().restoreState(st);
        hold->bus().ioWrite(0x000d, 0xa5); hold->bus().ioWrite(0x000f, 0x00); hold->bus().ioWrite(0x000e, 0x08);
        while (hold->masterTicks() < irqTrigger + 64) hold->stepInstruction();
        heldAtMidframe = hold->cpu().irqPending() && hold->cpu().irqVector() == 0xa5;
        while (hold->masterTicks() < frameEdge + 64) hold->stepInstruction();
        clearedAtVblank = !hold->cpu().irqPending();
    }
    t.check(holdLoaded && heldAtMidframe && clearedAtVblank,
            "raster IRQ hold mode persists then clears at VBLANK end");

    std::unique_ptr<Emulator> accepted(new Emulator()); std::string acceptedError;
    bool acceptedLoaded = accepted->loadEmbeddedRomSet(acceptedError);
    bool pulseAccepted = false;
    if (acceptedLoaded) {
        // Phase the Z80 so an instruction boundary lands at tick 20024, inside
        // the raster pulse window [20020,20028).  LD A,n is 7T and 624 NOPs
        // add 2496T, for exactly 2503T = 20024 master ticks.
        accepted->bus().write8(0xe800, 0x3e);
        accepted->bus().write8(0xe801, 0x00);
        for (u16 a = 0xe802; a < 0xeb00; ++a) accepted->bus().write8(a, 0x00);
        Z80StateSnapshot st = accepted->cpu().captureState();
        st.halted = false; st.regs.pc = 0xe800; st.regs.sp = 0xfffe;
        st.regs.interrupt_mode = 1; st.regs.iff1 = st.regs.iff2 = true; st.ei_delay = 0;
        accepted->cpu().restoreState(st);
        accepted->bus().ioWrite(0x000d, 0xff); accepted->bus().ioWrite(0x000f, 0x00); accepted->bus().ioWrite(0x000e, 0x0c);
        while (accepted->masterTicks() < irqTrigger + 128 && accepted->cpu().registers().pc != 0x0038)
            accepted->stepInstruction();
        pulseAccepted = accepted->cpu().registers().pc == 0x0038;
    }
    t.check(acceptedLoaded && pulseAccepted, "raster IRQ pulse is observable at Z80 instruction boundary");

    std::unique_ptr<Emulator> wd(new Emulator()); std::string wdError;
    bool wdLoaded = wd->loadEmbeddedRomSet(wdError);
    bool watchdogReset = false;
    if (wdLoaded) {
        wd->bus().write8(0xe200, 0x7c); wd->bus().write8(0xe800, 0x6c);
        Z80StateSnapshot st = wd->cpu().captureState();
        st.halted = true; st.regs.pc = 0x4321; st.regs.iff1 = st.regs.iff2 = false; st.ei_delay = 0;
        wd->cpu().restoreState(st);
        wd->runFrames(ProfessorPacTiming::WatchdogVblanks);
        watchdogReset = wd->cpu().registers().pc == 0x0000 && wd->bus().bank4000() == 0 &&
                        wd->bus().peek8(0xe200) == 0x7c && wd->bus().peek8(0xe800) == 0x6c;
    }
    t.check(wdLoaded && watchdogReset, "128-VBLANK watchdog reset preserves board RAM/NVRAM");

    std::unique_ptr<Emulator> kicked(new Emulator()); std::string kickedError;
    bool kickedLoaded = kicked->loadEmbeddedRomSet(kickedError);
    bool kickExtends = false;
    if (kickedLoaded) {
        Z80StateSnapshot st = kicked->cpu().captureState();
        st.halted = true; st.regs.pc = 0x4321; st.regs.iff1 = st.regs.iff2 = false; st.ei_delay = 0;
        kicked->cpu().restoreState(st);
        kicked->runFrames(100);
        (void)kicked->bus().ioRead(0x0010);
        kicked->runFrames(100);
        kickExtends = kicked->cpu().halted() && kicked->cpu().registers().pc == 0x4321 &&
                      kicked->bus().watchdogKicks() == 1;
    }
    t.check(kickedLoaded && kickExtends, "Astrocade SO0 watchdog strobe extends reset deadline");

    // Full-board deterministic smoke on a fresh machine. This covers raster
    // IRQ scheduling, watchdog strobes, banks, video and sound together without
    // allowing the unit tests above to contaminate battery-backed state.
    std::unique_ptr<Emulator> boot(new Emulator());
    std::string bootError;
    const bool bootLoaded = boot->loadEmbeddedRomSet(bootError);
    if (!bootLoaded) {
        t.check(false, "1200-frame integrated boot/title/timing smoke");
        t.check(false, "Coin/1-player/Answer-A gameplay reaches live question EPROM bank");
        return;
    }
    boot->runFrames(1200);
    std::size_t lit = 0;
    const std::vector<u32>& fb = boot->video().framebuffer();
    for (std::size_t i = 0; i < fb.size(); ++i) if ((fb[i] & 0x00ffffffu) != 0) ++lit;
    t.check(boot->frameCounter() == 1200 && lit > 1000 && boot->cpu().timingOverruns() == 0,
            "1200-frame integrated boot/title/timing smoke");
    t.check(boot->cpu().registers().interrupt_mode == 2 && boot->cpu().registers().i == 0xfe &&
            boot->bus().interruptEnable() == 0x08 && boot->bus().interruptScanline() == 0x3a &&
            boot->bus().interruptVector() == 0xa6 && boot->bus().vblankRegister() == 0xc8,
            "game establishes expected IM2/raster/video timing registers");

    // Exercise the actual cabinet flow far enough to consume question-board
    // data: insert a coin, choose one player, then answer A. Real switches are
    // held longer than a single emulated frame, hence the 30-frame Start/Answer
    // pulses here.
    boot->input().state().coin1 = true;
    boot->runFrames(3);
    boot->input().state().coin1 = false;
    boot->runFrames(90);
    boot->input().state().start1 = true;
    boot->runFrames(30);
    boot->input().state().start1 = false;
    boot->runFrames(600);
    boot->input().state().p1_a = true;
    boot->runFrames(30);
    boot->input().state().p1_a = false;
    boot->runFrames(600);
    const u8 liveQuestionBank = boot->bus().bank4000();
    t.check(boot->frameCounter() == 2553 && liveQuestionBank >= 4 && liveQuestionBank <= 43 &&
            boot->cpu().timingOverruns() == 0,
            "Coin/1-player/Answer-A gameplay reaches live question EPROM bank");
}

} // namespace

bool runSelfTests(std::ostream& out) {
    TestContext t(out);
    out << "Professor Pac-Man deterministic backend self-test\n";
    testZ80(t);
    testVideo(t);
    testInput(t);
    testAudio(t);
    testBoard(t);
    out << "Self-test result: " << t.passed << " passed, " << t.failed << " failed\n";
    return t.failed == 0;
}

} // namespace board_professorpacman
