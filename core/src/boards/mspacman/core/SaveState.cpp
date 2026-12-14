#include "SaveState.h"
#include "Emulator.h"
#include <cstring>
#include <fstream>
#include <cstdio>
#include <limits>
#include <vector>

namespace board_mspacman {
namespace {

const char kMagic[8] = {'M','S','P','S','T','A','T','E'};
const u32 kVersion = 3;
const u32 kOldestSupportedVersion = 3;
const u64 kMaxPayload = 64ULL * 1024ULL * 1024ULL;
const u32 kMaxScheduledControls = 100000;

u64 fnv1a(const u8* data, std::size_t size) {
    u64 h = 1469598103934665603ULL;
    for (std::size_t i = 0; i < size; ++i) {
        h ^= static_cast<u64>(data[i]);
        h *= 1099511628211ULL;
    }
    return h;
}

u64 romFingerprint(const Emulator& emulator) {
    // Ms. Pac-Man has two immutable 64 KiB daughterboard decode images. Hash
    // both, independent of the live overlay-latch selection, so a valid state
    // can always be loaded regardless of which decode bank is currently active.
    u64 h = 1469598103934665603ULL;
    const std::array<u8, 0x10000>& normal = emulator.bus().normalRom();
    const std::array<u8, 0x10000>& decoded = emulator.bus().decodedRom();
    for (std::size_t i = 0; i < normal.size(); ++i) { h ^= static_cast<u64>(normal[i]); h *= 1099511628211ULL; }
    for (std::size_t i = 0; i < decoded.size(); ++i) { h ^= static_cast<u64>(decoded[i]); h *= 1099511628211ULL; }
    return h;
}

class Writer {
public:
    void u8v(u8 v) { data.push_back(v); }
    void boolv(bool v) { u8v(v ? 1 : 0); }
    void u16v(u16 v) { u8v(static_cast<u8>(v)); u8v(static_cast<u8>(v >> 8)); }
    void u32v(u32 v) {
        for (int i = 0; i < 4; ++i) u8v(static_cast<u8>(v >> (i * 8)));
    }
    void s32v(int v) { u32v(static_cast<u32>(static_cast<s32>(v))); }
    void u64v(u64 v) {
        for (int i = 0; i < 8; ++i) u8v(static_cast<u8>(v >> (i * 8)));
    }
    template <std::size_t N>
    void bytes(const std::array<u8, N>& a) { data.insert(data.end(), a.begin(), a.end()); }
    std::vector<u8> data;
};

class Reader {
public:
    explicit Reader(const std::vector<u8>& d) : data(d), pos(0), ok(true) {}
    u8 u8v() {
        if (pos >= data.size()) { ok = false; return 0; }
        return data[pos++];
    }
    bool boolv() {
        const u8 v = u8v();
        if (v > 1) ok = false;
        return v != 0;
    }
    u16 u16v() {
        u16 v = 0;
        for (int i = 0; i < 2; ++i) v |= static_cast<u16>(u8v()) << (i * 8);
        return v;
    }
    u32 u32v() {
        u32 v = 0;
        for (int i = 0; i < 4; ++i) v |= static_cast<u32>(u8v()) << (i * 8);
        return v;
    }
    int s32v() { return static_cast<int>(static_cast<s32>(u32v())); }
    u64 u64v() {
        u64 v = 0;
        for (int i = 0; i < 8; ++i) v |= static_cast<u64>(u8v()) << (i * 8);
        return v;
    }
    template <std::size_t N>
    void bytes(std::array<u8, N>& a) {
        for (std::size_t i = 0; i < N; ++i) a[i] = u8v();
    }
    bool finished() const { return ok && pos == data.size(); }
    const std::vector<u8>& data;
    std::size_t pos;
    bool ok;
};

void writeRegs(Writer& w, const Z80Registers& r) {
    w.u16v(r.af); w.u16v(r.bc); w.u16v(r.de); w.u16v(r.hl);
    w.u16v(r.af_alt); w.u16v(r.bc_alt); w.u16v(r.de_alt); w.u16v(r.hl_alt);
    w.u16v(r.ix); w.u16v(r.iy); w.u16v(r.sp); w.u16v(r.pc);
    w.u8v(r.i); w.u8v(r.r); w.boolv(r.iff1); w.boolv(r.iff2); w.u8v(r.interrupt_mode);
}

void readRegs(Reader& r, Z80Registers& z) {
    z.af=r.u16v(); z.bc=r.u16v(); z.de=r.u16v(); z.hl=r.u16v();
    z.af_alt=r.u16v(); z.bc_alt=r.u16v(); z.de_alt=r.u16v(); z.hl_alt=r.u16v();
    z.ix=r.u16v(); z.iy=r.u16v(); z.sp=r.u16v(); z.pc=r.u16v();
    z.i=r.u8v(); z.r=r.u8v(); z.iff1=r.boolv(); z.iff2=r.boolv(); z.interrupt_mode=r.u8v();
    if (z.interrupt_mode > 2) r.ok = false;
}

void writeInputState(Writer& w, const InputState& s) {
    w.boolv(s.p1_up); w.boolv(s.p1_down); w.boolv(s.p1_left); w.boolv(s.p1_right);
    w.boolv(s.p2_up); w.boolv(s.p2_down); w.boolv(s.p2_left); w.boolv(s.p2_right);
    w.boolv(s.coin1); w.boolv(s.coin2); w.boolv(s.start1); w.boolv(s.start2);
    w.boolv(s.service1); w.boolv(s.service_test); w.boolv(s.rack_advance); w.boolv(s.cocktail_cabinet);
}

void readInputState(Reader& r, InputState& s) {
    s.p1_up=r.boolv(); s.p1_down=r.boolv(); s.p1_left=r.boolv(); s.p1_right=r.boolv();
    s.p2_up=r.boolv(); s.p2_down=r.boolv(); s.p2_left=r.boolv(); s.p2_right=r.boolv();
    s.coin1=r.boolv(); s.coin2=r.boolv(); s.start1=r.boolv(); s.start2=r.boolv();
    s.service1=r.boolv(); s.service_test=r.boolv(); s.rack_advance=r.boolv(); s.cocktail_cabinet=r.boolv();
}

void serialize(Writer& w, const EmulatorRuntimeStateSnapshot& s, u64 romHash) {
    w.u64v(romHash);
    w.boolv(s.rom_loaded);

    writeRegs(w, s.cpu.regs);
    w.boolv(s.cpu.halted); w.boolv(s.cpu.irq_pending); w.boolv(s.cpu.nmi_pending);
    w.u8v(s.cpu.irq_vector); w.s32v(s.cpu.ei_delay); w.u64v(s.cpu.total_cycles);
    w.u64v(s.cpu.instructions_executed); w.u16v(s.cpu.last_pc); w.u8v(s.cpu.last_opcode);
    w.s32v(s.cpu.step_tstates); w.u64v(s.cpu.timing_overruns);

    w.bytes(s.bus.video_ram); w.bytes(s.bus.color_ram); w.bytes(s.bus.work_ram);
    w.bytes(s.bus.sprite_ram); w.bytes(s.bus.sprite_coords);
    w.boolv(s.bus.irq_enable); w.boolv(s.bus.sound_enable); w.boolv(s.bus.flip_screen);
    w.boolv(s.bus.ms_decode_enabled);
    w.u8v(s.bus.interrupt_vector); w.bytes(s.bus.output_latch);
    w.u64v(s.bus.coin_counter_pulses); w.u64v(s.bus.watchdog_writes);

    w.boolv(s.audio.enabled); w.bytes(s.audio.registers);
    for (std::size_t i = 0; i < s.audio.voices.size(); ++i) {
        w.u32v(s.audio.voices[i].frequency); w.u32v(s.audio.voices[i].accumulator);
        w.u8v(s.audio.voices[i].waveform); w.u8v(s.audio.voices[i].volume);
    }
    w.u32v(s.audio.cycle_remainder); w.u64v(s.audio.samples_generated);
    w.u64v(s.audio.register_writes); w.u64v(s.audio.nonzero_register_writes);

    writeInputState(w, s.input.state); w.u8v(s.input.dsw1); w.u8v(s.input.dsw2);

    w.u64v(s.machine_cycle); w.u64v(s.reset_epoch_cycle); w.u64v(s.frame_counter);
    w.u64v(s.next_scanline_cycle); w.u64v(s.next_vblank_cycle); w.u64v(s.next_frame_cycle);
    w.s32v(s.current_scanline); w.boolv(s.vblank_active);
    w.u64v(s.last_watchdog_writes); w.u32v(s.watchdog_age_vblanks);
    w.boolv(s.pending_watchdog_reset); w.u64v(s.watchdog_reset_count); w.u64v(s.soft_reset_count);

    w.u64v(s.scheduled_control_sequence);
    w.u32v(static_cast<u32>(s.scheduled_controls.size()));
    for (std::size_t i = 0; i < s.scheduled_controls.size(); ++i) {
        const EmulatorScheduledControlSnapshot& e = s.scheduled_controls[i];
        w.u64v(e.cycle); w.u32v(static_cast<u32>(e.control)); w.boolv(e.pressed); w.u64v(e.sequence);
    }
}

bool deserialize(Reader& r, EmulatorRuntimeStateSnapshot& s, u64 expectedRomHash, std::string& error) {
    const u64 hash = r.u64v();
    if (!r.ok || hash != expectedRomHash) {
        error = "Save state belongs to a different embedded Ms. Pac-Man ROM build.";
        return false;
    }
    s.rom_loaded = r.boolv();
    readRegs(r, s.cpu.regs);
    s.cpu.halted=r.boolv(); s.cpu.irq_pending=r.boolv(); s.cpu.nmi_pending=r.boolv();
    s.cpu.irq_vector=r.u8v(); s.cpu.ei_delay=r.s32v(); s.cpu.total_cycles=r.u64v();
    s.cpu.instructions_executed=r.u64v(); s.cpu.last_pc=r.u16v(); s.cpu.last_opcode=r.u8v();
    s.cpu.step_tstates=r.s32v(); s.cpu.timing_overruns=r.u64v();

    r.bytes(s.bus.video_ram); r.bytes(s.bus.color_ram); r.bytes(s.bus.work_ram);
    r.bytes(s.bus.sprite_ram); r.bytes(s.bus.sprite_coords);
    s.bus.irq_enable=r.boolv(); s.bus.sound_enable=r.boolv(); s.bus.flip_screen=r.boolv();
    s.bus.ms_decode_enabled=r.boolv();
    s.bus.interrupt_vector=r.u8v(); r.bytes(s.bus.output_latch);
    s.bus.coin_counter_pulses=r.u64v(); s.bus.watchdog_writes=r.u64v();

    s.audio.enabled=r.boolv(); r.bytes(s.audio.registers);
    for (std::size_t i = 0; i < s.audio.voices.size(); ++i) {
        s.audio.voices[i].frequency=r.u32v(); s.audio.voices[i].accumulator=r.u32v();
        s.audio.voices[i].waveform=r.u8v(); s.audio.voices[i].volume=r.u8v();
        if (s.audio.voices[i].waveform > 7 || s.audio.voices[i].volume > 15) r.ok = false;
    }
    s.audio.cycle_remainder=r.u32v(); s.audio.samples_generated=r.u64v();
    s.audio.register_writes=r.u64v(); s.audio.nonzero_register_writes=r.u64v();

    readInputState(r, s.input.state); s.input.dsw1=r.u8v(); s.input.dsw2=r.u8v();

    s.machine_cycle=r.u64v(); s.reset_epoch_cycle=r.u64v(); s.frame_counter=r.u64v();
    s.next_scanline_cycle=r.u64v(); s.next_vblank_cycle=r.u64v(); s.next_frame_cycle=r.u64v();
    s.current_scanline=r.s32v(); s.vblank_active=r.boolv();
    s.last_watchdog_writes=r.u64v(); s.watchdog_age_vblanks=r.u32v();
    s.pending_watchdog_reset=r.boolv(); s.watchdog_reset_count=r.u64v(); s.soft_reset_count=r.u64v();
    if (s.current_scanline < 0 || s.current_scanline >= 264) r.ok = false;

    s.scheduled_control_sequence=r.u64v();
    const u32 count=r.u32v();
    if (count > kMaxScheduledControls) r.ok = false;
    s.scheduled_controls.clear();
    if (r.ok) s.scheduled_controls.reserve(count);
    for (u32 i = 0; i < count && r.ok; ++i) {
        EmulatorScheduledControlSnapshot e;
        e.cycle=r.u64v();
        const u32 control=r.u32v();
        if (control > static_cast<u32>(TestControl::CocktailCabinet)) r.ok = false;
        e.control=static_cast<TestControl>(control);
        e.pressed=r.boolv(); e.sequence=r.u64v();
        s.scheduled_controls.push_back(e);
    }
    if (!r.ok) {
        error = "Save state is truncated or contains invalid data.";
        return false;
    }
    return true;
}

void serializeVideo(Writer& w, const PacmanVideoStateSnapshot& v) {
    w.boolv(v.flip_screen);
    w.boolv(v.dirty);
    for (std::size_t i = 0; i < v.raw_framebuffer.size(); ++i) w.u32v(v.raw_framebuffer[i]);
    for (std::size_t i = 0; i < v.framebuffer.size(); ++i) w.u32v(v.framebuffer[i]);
    for (std::size_t i = 0; i < v.indirect_palette.size(); ++i) w.u32v(v.indirect_palette[i]);
    for (std::size_t i = 0; i < v.sprites.size(); ++i) {
        w.u8v(v.sprites[i].code); w.u8v(v.sprites[i].color);
        w.s32v(v.sprites[i].x); w.s32v(v.sprites[i].y);
        w.boolv(v.sprites[i].flip_x); w.boolv(v.sprites[i].flip_y);
    }
}

bool deserializeVideo(Reader& r, PacmanVideoStateSnapshot& v, std::string& error) {
    v.flip_screen = r.boolv();
    v.dirty = r.boolv();
    v.raw_framebuffer.resize(static_cast<std::size_t>(PacmanVideo::RawWidth) * PacmanVideo::RawHeight);
    v.framebuffer.resize(static_cast<std::size_t>(PacmanVideo::NativeWidth) * PacmanVideo::NativeHeight);
    for (std::size_t i = 0; i < v.raw_framebuffer.size(); ++i) v.raw_framebuffer[i] = r.u32v();
    for (std::size_t i = 0; i < v.framebuffer.size(); ++i) v.framebuffer[i] = r.u32v();
    for (std::size_t i = 0; i < v.indirect_palette.size(); ++i) v.indirect_palette[i] = r.u32v();
    for (std::size_t i = 0; i < v.sprites.size(); ++i) {
        v.sprites[i].code = r.u8v(); v.sprites[i].color = r.u8v();
        v.sprites[i].x = r.s32v(); v.sprites[i].y = r.s32v();
        v.sprites[i].flip_x = r.boolv(); v.sprites[i].flip_y = r.boolv();
    }
    if (!r.ok) {
        error = "Save-state video snapshot is truncated or invalid.";
        return false;
    }
    return true;
}

void writeLe32(std::ofstream& out, u32 v) {
    char b[4]; for (int i=0;i<4;++i) b[i]=static_cast<char>((v>>(8*i))&0xff); out.write(b,4);
}
void writeLe64(std::ofstream& out, u64 v) {
    char b[8]; for (int i=0;i<8;++i) b[i]=static_cast<char>((v>>(8*i))&0xff); out.write(b,8);
}
bool readLe32(std::ifstream& in, u32& v) {
    unsigned char b[4]; if (!in.read(reinterpret_cast<char*>(b),4)) return false;
    v=0; for (int i=0;i<4;++i) v|=static_cast<u32>(b[i])<<(8*i); return true;
}
bool readLe64(std::ifstream& in, u64& v) {
    unsigned char b[8]; if (!in.read(reinterpret_cast<char*>(b),8)) return false;
    v=0; for (int i=0;i<8;++i) v|=static_cast<u64>(b[i])<<(8*i); return true;
}

} // namespace

bool SaveStateFile::save(const Emulator& emulator, const std::string& path, std::string& error) {
    error.clear();
    if (!emulator.romLoaded()) { error = "No ROM is loaded."; return false; }

    Writer payload;
    serialize(payload, emulator.captureRuntimeStateSnapshot(), romFingerprint(emulator));
    // This format additionally stores the in-progress raster/display cache. This
    // makes a user save-state visually exact even when captured mid-frame.
    serializeVideo(payload, emulator.video().captureState());
    // It also persists physical SW8 Video Freeze separately because it is a
    // hardware WAIT/freeze line rather than a ROM-readable DSW1 bit.
    payload.boolv(emulator.input().state().video_freeze);
    const u64 checksum = fnv1a(payload.data.data(), payload.data.size());

    const std::string temp = path + ".tmp";
    std::ofstream out(temp.c_str(), std::ios::binary | std::ios::trunc);
    if (!out) { error = "Could not create save-state file: " + temp; return false; }
    out.write(kMagic, sizeof(kMagic));
    writeLe32(out, kVersion);
    writeLe64(out, static_cast<u64>(payload.data.size()));
    writeLe64(out, checksum);
    if (!payload.data.empty()) out.write(reinterpret_cast<const char*>(payload.data.data()), payload.data.size());
    out.close();
    if (!out) { std::remove(temp.c_str()); error = "Failed while writing save-state file."; return false; }
    if (std::rename(temp.c_str(), path.c_str()) != 0) {
        std::remove(temp.c_str()); error = "Could not replace save-state file: " + path; return false;
    }
    return true;
}

bool SaveStateFile::load(Emulator& emulator, const std::string& path, std::string& error) {
    error.clear();
    if (!emulator.romLoaded()) { error = "No ROM is loaded."; return false; }

    std::ifstream in(path.c_str(), std::ios::binary);
    if (!in) { error = "No save state exists in this slot."; return false; }
    char magic[8];
    u32 version=0; u64 payloadSize=0; u64 checksum=0;
    if (!in.read(magic, sizeof(magic)) || std::memcmp(magic, kMagic, sizeof(kMagic)) != 0 ||
        !readLe32(in, version) || !readLe64(in, payloadSize) || !readLe64(in, checksum)) {
        error = "Save-state header is invalid or truncated."; return false;
    }
    if (version < kOldestSupportedVersion || version > kVersion) {
        error = "Unsupported save-state version."; return false;
    }
    if (payloadSize > kMaxPayload || payloadSize > static_cast<u64>(std::numeric_limits<std::size_t>::max())) {
        error = "Save-state payload is unreasonably large."; return false;
    }
    std::vector<u8> payload(static_cast<std::size_t>(payloadSize));
    if (!payload.empty() && !in.read(reinterpret_cast<char*>(payload.data()), payload.size())) {
        error = "Save-state payload is truncated."; return false;
    }
    char extra;
    if (in.read(&extra,1)) { error = "Save-state file contains unexpected trailing data."; return false; }
    if (fnv1a(payload.data(), payload.size()) != checksum) { error = "Save-state checksum failed."; return false; }

    EmulatorRuntimeStateSnapshot state;
    Reader reader(payload);
    if (!deserialize(reader, state, romFingerprint(emulator), error)) return false;

    PacmanVideoStateSnapshot video;
    if (version >= 2) {
        if (!deserializeVideo(reader, video, error)) return false;
    }
    if (version >= 3) state.input.state.video_freeze = reader.boolv();
    else state.input.state.video_freeze = false;
    if (!reader.finished()) {
        error = "Save state is truncated or contains unexpected data.";
        return false;
    }

    if (!emulator.restoreRuntimeStateSnapshot(state)) {
        error = "Could not restore the save state."; return false;
    }
    if (version >= 2 && !emulator.video().restoreState(video)) {
        error = "Could not restore the save-state video snapshot."; return false;
    }
    return true;
}

} // namespace board_mspacman
