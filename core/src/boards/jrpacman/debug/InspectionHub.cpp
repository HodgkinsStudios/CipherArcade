#include "InspectionHub.h"
#include "../core/Emulator.h"
#include "../core/Timing.h"
#include <fstream>
#include <iomanip>
#include <sstream>

namespace board_jrpacman {

namespace {
const char* inputControlName(unsigned index) {
    static const char* names[] = {
        "P1Up","P1Down","P1Left","P1Right","P2Up","P2Down","P2Left","P2Right",
        "Coin1","Coin2","Start1","Start2","Coin3","ServiceTest","RackAdvance","CocktailCabinet"
    };
    return index < 16 ? names[index] : "Unknown";
}

const char* mappedRegionName(u16 address, TraceEvent::Type type) {
    if (address <= 0x3fff || (address >= 0x8000 && address <= 0xdfff)) return "program_rom";
    if (address >= 0x4000 && address <= 0x47ff) return "video_ram";
    if (address >= 0x4800 && address <= 0x4fef) return "work_ram";
    if (address >= 0x4ff0 && address <= 0x4fff) return "sprite_attribute_ram";
    if (type == TraceEvent::MemoryRead) {
        if (address >= 0x5000 && address <= 0x503f) return "IN0";
        if (address >= 0x5040 && address <= 0x507f) return "IN1";
        if (address >= 0x5080 && address <= 0x50bf) return "DSW1";
    } else if (type == TraceEvent::MemoryWrite) {
        if (address >= 0x5000 && address <= 0x5007) return "output_latch_1";
        if (address >= 0x5040 && address <= 0x505f) return "namco_wsg_registers";
        if (address >= 0x5060 && address <= 0x506f) return "sprite_coordinates";
        if (address >= 0x5070 && address <= 0x5077) return "video_latch_2";
        if (address == 0x5080) return "playfield_scroll";
        if (address == 0x50c0) return "watchdog_pet";
    }
    return "unmapped_or_mirror";
}
}

InspectionHub::InspectionHub()
    : emulator_(0), trace_reads_(false), trace_writes_(false), trace_instructions_(false),
      sequence_(0), trace_limit_(65536) {}

void InspectionHub::attach(Emulator* emulator) { emulator_ = emulator; }
void InspectionHub::clear() { trace_.clear(); sequence_ = 0; }

void InspectionHub::setTraceLimit(std::size_t limit) {
    trace_limit_ = limit == 0 ? 1 : limit;
    while (trace_.size() > trace_limit_) trace_.pop_front();
}

void InspectionHub::push(TraceEvent::Type type, u16 address, u8 value, int cycles, const std::string& text) {
    TraceEvent e;
    e.type = type;
    e.sequence = ++sequence_;
    e.address = address;
    e.value = value;
    e.cycles = cycles;
    e.machine_cycle = emulator_ ? emulator_->machineCycle() : 0;
    e.text = text;
    trace_.push_back(e);
    while (trace_.size() > trace_limit_) trace_.pop_front();
}

void InspectionHub::onMemoryRead(u16 a, u8 v) { if (trace_reads_) push(TraceEvent::MemoryRead, a, v, 0, ""); }
void InspectionHub::onMemoryWrite(u16 a, u8 v) { if (trace_writes_) push(TraceEvent::MemoryWrite, a, v, 0, ""); }
void InspectionHub::onIoRead(u16 p, u8 v) { if (trace_reads_) push(TraceEvent::IoRead, p, v, 0, ""); }
void InspectionHub::onIoWrite(u16 p, u8 v) { if (trace_writes_) push(TraceEvent::IoWrite, p, v, 0, ""); }
void InspectionHub::onInterruptAcknowledge(u8 v) { push(TraceEvent::InterruptAcknowledge, 0, v, 7, "irq_ack"); }
void InspectionHub::onInstruction(u16 pc, u8 opcode, int cycles) { if (trace_instructions_) push(TraceEvent::Instruction, pc, opcode, cycles, ""); }
void InspectionHub::onVblankStart() { push(TraceEvent::VblankStart, 0, 0, 0, "vblank"); }
void InspectionHub::onFrame() { push(TraceEvent::FrameBoundary, 0, 0, 0, "frame"); }
void InspectionHub::onWatchdogReset() { push(TraceEvent::WatchdogReset, 0, 0, 0, "watchdog"); }
void InspectionHub::onReset() { push(TraceEvent::ResetEvent, 0, 0, 0, "reset"); }
void InspectionHub::onRomLoaded(const std::string& path) { push(TraceEvent::RomLoaded, 0, 0, 0, path); }
void InspectionHub::onInputChange(int control, bool pressed) {
    push(TraceEvent::InputChange, static_cast<u16>(control), pressed ? 1 : 0, 0, pressed ? "pressed" : "released");
}

std::string InspectionHub::hex2(u8 v) { std::ostringstream o; o << std::hex << std::uppercase << std::setw(2) << std::setfill('0') << int(v); return o.str(); }
std::string InspectionHub::hex4(u16 v) { std::ostringstream o; o << std::hex << std::uppercase << std::setw(4) << std::setfill('0') << int(v); return o.str(); }

std::string InspectionHub::jsonEscape(const std::string& s) {
    std::string o;
    for (std::size_t i = 0; i < s.size(); ++i) {
        const char c = s[i];
        if (c == '\\' || c == '"') { o += '\\'; o += c; }
        else if (c == '\n') o += "\\n";
        else if (c == '\r') o += "\\r";
        else if (c == '\t') o += "\\t";
        else o += c;
    }
    return o;
}

const char* InspectionHub::traceTypeName(TraceEvent::Type type) {
    switch (type) {
        case TraceEvent::MemoryRead: return "memory_read";
        case TraceEvent::MemoryWrite: return "memory_write";
        case TraceEvent::IoRead: return "io_read";
        case TraceEvent::IoWrite: return "io_write";
        case TraceEvent::InterruptAcknowledge: return "interrupt_acknowledge";
        case TraceEvent::Instruction: return "instruction";
        case TraceEvent::VblankStart: return "vblank_start";
        case TraceEvent::FrameBoundary: return "frame_boundary";
        case TraceEvent::WatchdogReset: return "watchdog_reset";
        case TraceEvent::ResetEvent: return "reset";
        case TraceEvent::RomLoaded: return "rom_loaded";
        case TraceEvent::InputChange: return "input_change";
    }
    return "unknown";
}

std::string InspectionHub::snapshotJson(bool includeMemory) const {
    if (!emulator_) return "{}";
    const Z80Registers& r = emulator_->cpu().registers();
    const Bus& bus = emulator_->bus();
    const PacmanInput& input = emulator_->input();
    const InputState& in = input.state();

    std::ostringstream o;
    o << "{\n";
    o << "  \"schema\": \"board_jrpacman.machine_state\",\n";
    o << "  \"schema_version\": 2,\n";
    o << "  \"rom_loaded\": " << (emulator_->romLoaded() ? "true" : "false") << ",\n";
    o << "  \"rom_path\": \"" << jsonEscape(emulator_->romSet().sourcePath()) << "\",\n";
    o << "  \"frame\": " << emulator_->frameCounter() << ",\n";
    o << "  \"machine_cycle\": " << emulator_->machineCycle() << ",\n";
    o << "  \"cpu_cycles\": " << emulator_->cpu().totalCycles() << ",\n"; // compatibility alias
    o << "  \"cpu_cycles_since_cpu_reset\": " << emulator_->cpu().totalCycles() << ",\n";
    o << "  \"timing\": {\n"
      << "    \"master_clock_hz\": " << PacmanTiming::MasterClockHz
      << ", \"cpu_clock_hz\": " << PacmanTiming::CpuClockHz
      << ", \"pixel_clock_hz\": " << PacmanTiming::PixelClockHz
      << ", \"wsg_clock_hz\": " << PacmanTiming::WsgClockHz << ",\n"
      << "    \"horizontal_total\": " << PacmanTiming::HorizontalTotal
      << ", \"vertical_total\": " << PacmanTiming::VerticalTotal
      << ", \"visible_width\": " << PacmanTiming::VisibleWidth
      << ", \"visible_height\": " << PacmanTiming::VisibleHeight
      << ", \"cpu_cycles_per_frame\": " << PacmanTiming::CpuCyclesPerFrame
      << ", \"vblank_start_cpu_cycle\": " << PacmanTiming::VblankStartCpuCycle << "\n  },\n";
    o << "  \"scheduler\": {\n"
      << "    \"reset_epoch_cycle\": " << emulator_->resetEpochCycle()
      << ", \"cycles_since_reset\": " << emulator_->cyclesSinceReset()
      << ", \"next_scanline_cycle\": " << emulator_->nextScanlineCycle()
      << ", \"next_vblank_cycle\": " << emulator_->nextVblankCycle()
      << ", \"next_frame_cycle\": " << emulator_->nextFrameCycle() << ",\n"
      << "    \"scanline\": " << emulator_->currentScanline()
      << ", \"horizontal_pixel\": " << emulator_->horizontalPixel()
      << ", \"vblank_active\": " << (emulator_->vblankActive() ? "true" : "false")
      << "\n  },\n";

    o << "  \"cpu\": {\n";
    o << "    \"AF\": \"" << hex4(r.af) << "\", \"BC\": \"" << hex4(r.bc) << "\", \"DE\": \"" << hex4(r.de) << "\", \"HL\": \"" << hex4(r.hl) << "\",\n";
    o << "    \"AF_ALT\": \"" << hex4(r.af_alt) << "\", \"BC_ALT\": \"" << hex4(r.bc_alt) << "\", \"DE_ALT\": \"" << hex4(r.de_alt) << "\", \"HL_ALT\": \"" << hex4(r.hl_alt) << "\",\n";
    o << "    \"IX\": \"" << hex4(r.ix) << "\", \"IY\": \"" << hex4(r.iy) << "\", \"SP\": \"" << hex4(r.sp) << "\", \"PC\": \"" << hex4(r.pc) << "\",\n";
    o << "    \"I\": \"" << hex2(r.i) << "\", \"R\": \"" << hex2(r.r) << "\", \"IFF1\": " << (r.iff1 ? "true" : "false") << ", \"IFF2\": " << (r.iff2 ? "true" : "false") << ", \"IM\": " << int(r.interrupt_mode) << ",\n";
    o << "    \"halted\": " << (emulator_->cpu().halted() ? "true" : "false")
      << ", \"irq_pending\": " << (emulator_->cpu().irqPending() ? "true" : "false")
      << ", \"nmi_pending\": " << (emulator_->cpu().nmiPending() ? "true" : "false")
      << ", \"irq_vector\": \"" << hex2(emulator_->cpu().irqVector()) << "\""
      << ", \"instructions\": " << emulator_->cpu().instructionsExecuted()
      << ", \"last_pc\": \"" << hex4(emulator_->cpu().lastInstructionPC()) << "\""
      << ", \"last_opcode\": \"" << hex2(emulator_->cpu().lastOpcode()) << "\""
      << ", \"ei_delay\": " << emulator_->cpu().eiDelay()
      << ", \"timing_overruns\": " << emulator_->cpu().timingOverruns() << "\n";
    o << "  },\n";

    o << "  \"board\": {\n";
    o << "    \"irq_enable\": " << (bus.irqEnabled() ? "true" : "false")
      << ", \"sound_enable\": " << (bus.soundEnabled() ? "true" : "false")
      << ", \"flip_screen\": " << (bus.flipScreen() ? "true" : "false")
      << ", \"aux_outputs_connected\": " << (bus.auxiliaryOutputsConnected() ? "true" : "false")
      << ", \"p1_lamp_physical\": " << (bus.playerOneLamp() ? "true" : "false")
      << ", \"p2_lamp_physical\": " << (bus.playerTwoLamp() ? "true" : "false")
      << ", \"coin_lockout_physical\": " << (bus.coinLockout() ? "true" : "false") << ",\n"
      << "    \"unconnected_latch_5004\": " << (bus.playerOneLampLatch() ? "true" : "false")
      << ", \"unconnected_latch_5005\": " << (bus.playerTwoLampLatch() ? "true" : "false")
      << ", \"unconnected_latch_5006\": " << (bus.coinLockoutLatch() ? "true" : "false") << ",\n";
    o << "    \"interrupt_vector\": \"" << hex2(bus.interruptVector()) << "\", \"coin_counter_pulses\": " << bus.coinCounterPulses()
      << ", \"watchdog_writes\": " << bus.watchdogWrites()
      << ", \"watchdog_age_vblanks\": " << emulator_->watchdogAgeVblanks()
      << ", \"watchdog_resets\": " << emulator_->watchdogResetCount()
      << ", \"soft_resets\": " << emulator_->softResetCount()
      << ", \"watchdog_reset_pending\": " << (emulator_->watchdogResetPending() ? "true" : "false") << ",\n";
    o << "    \"output_latch\": [";
    for (std::size_t i = 0; i < bus.outputLatch().size(); ++i) { if (i) o << ','; o << int(bus.outputLatch()[i]); }
    o << "],\n    \"video_latch\": [";
    for (std::size_t i = 0; i < bus.videoLatch().size(); ++i) { if (i) o << ','; o << int(bus.videoLatch()[i]); }
    o << "], \"scroll\": " << int(bus.scroll()) << "\n  },\n";

    o << "  \"input\": {\n";
    o << "    \"IN0\": \"" << hex2(input.readIN0()) << "\", \"IN1\": \"" << hex2(input.readIN1())
      << "\", \"DSW1\": \"" << hex2(input.readDSW1()) << "\", \"DSW2\": \"" << hex2(input.readDSW2()) << "\",\n";
    o << "    \"p1_up\": " << (in.p1_up ? "true" : "false") << ", \"p1_down\": " << (in.p1_down ? "true" : "false")
      << ", \"p1_left\": " << (in.p1_left ? "true" : "false") << ", \"p1_right\": " << (in.p1_right ? "true" : "false") << ",\n";
    o << "    \"p2_up\": " << (in.p2_up ? "true" : "false") << ", \"p2_down\": " << (in.p2_down ? "true" : "false")
      << ", \"p2_left\": " << (in.p2_left ? "true" : "false") << ", \"p2_right\": " << (in.p2_right ? "true" : "false") << ",\n";
    o << "    \"coin1\": " << (in.coin1 ? "true" : "false") << ", \"coin2\": " << (in.coin2 ? "true" : "false")
      << ", \"start1\": " << (in.start1 ? "true" : "false") << ", \"start2\": " << (in.start2 ? "true" : "false") << ",\n";
    o << "    \"coin3\": " << (in.coin3 ? "true" : "false")
      << ", \"service1\": " << (in.coin3 ? "true" : "false")  // legacy alias
      << ", \"service_test\": " << (in.service_test ? "true" : "false")
      << ", \"rack_advance\": " << (in.rack_advance ? "true" : "false") << ", \"cocktail_cabinet\": " << (in.cocktail_cabinet ? "true" : "false") << "\n";
    o << "  },\n";

    o << "  \"audio\": {\n    \"enabled\": " << (emulator_->audio().enabled() ? "true" : "false")
      << ",\n    \"sample_rate_hz\": " << PacmanTiming::AudioSampleRateHz
      << ", \"samples_generated\": " << emulator_->audio().samplesGenerated()
      << ", \"captured_sample_base_index\": " << emulator_->audio().capturedSampleBaseIndex()
      << ", \"captured_samples\": " << emulator_->audio().capturedSampleCount()
      << ", \"cycle_remainder\": " << emulator_->audio().cycleRemainder()
      << ",\n    \"register_writes\": " << emulator_->audio().registerWrites()
      << ", \"nonzero_register_writes\": " << emulator_->audio().nonZeroRegisterWrites()
      << ",\n    \"registers\": [";
    const std::array<u8,0x20>& ar = emulator_->audio().registers();
    for (std::size_t i = 0; i < ar.size(); ++i) { if (i) o << ','; o << int(ar[i]); }
    o << "],\n    \"voices\": [";
    const std::array<AudioVoiceState,3>& voices = emulator_->audio().voices();
    for (std::size_t i = 0; i < voices.size(); ++i) {
        if (i) o << ',';
        o << "{\"frequency\":" << voices[i].frequency << ",\"accumulator\":" << voices[i].accumulator
          << ",\"waveform\":" << int(voices[i].waveform) << ",\"volume\":" << int(voices[i].volume) << "}";
    }
    o << "]\n  },\n";

    o << "  \"video\": {\n    \"flip_screen\": " << (emulator_->video().flipScreen() ? "true" : "false")
      << ", \"palette_bank\": " << (emulator_->video().paletteBank() ? "true" : "false")
      << ", \"colortable_bank\": " << (emulator_->video().colorTableBank() ? "true" : "false")
      << ", \"background_priority\": " << (emulator_->video().backgroundPriority() ? "true" : "false")
      << ", \"char_bank\": " << (emulator_->video().charBank() ? "true" : "false")
      << ", \"sprite_bank\": " << (emulator_->video().spriteBank() ? "true" : "false")
      << ", \"scroll\": " << int(emulator_->video().scroll())
      << ", \"dirty\": " << (emulator_->video().dirty() ? "true" : "false")
      << ", \"width\": " << PacmanVideo::NativeWidth
      << ", \"height\": " << PacmanVideo::NativeHeight << ",\n    \"indirect_palette_argb\": [";
    const std::array<u32,32>& palette = emulator_->video().indirectPalette();
    for (std::size_t i = 0; i < palette.size(); ++i) {
        if (i) o << ',';
        o << "\"" << std::hex << std::uppercase << std::setw(8) << std::setfill('0') << palette[i] << std::dec << "\"";
    }
    o << "],\n    \"sprites\": [";
    const std::array<SpriteState,8>& sprites = emulator_->video().spriteStates();
    for (std::size_t i = 0; i < sprites.size(); ++i) {
        if (i) o << ',';
        o << "{\"code\":" << int(sprites[i].code) << ",\"color\":" << int(sprites[i].color)
          << ",\"x\":" << int(sprites[i].x) << ",\"y\":" << int(sprites[i].y)
          << ",\"flip_x\":" << (sprites[i].flip_x ? "true" : "false")
          << ",\"flip_y\":" << (sprites[i].flip_y ? "true" : "false") << "}";
    }
    o << "]\n  },\n";

    o << "  \"scheduled_input_count\": " << emulator_->scheduledControlCount()
      << ",\n  \"next_scheduled_input_cycle\": ";
    if (emulator_->scheduledControlCount()) o << emulator_->nextScheduledControlCycle();
    else o << "null";
    o << ",\n  \"trace_size\": " << trace_.size()
      << ",\n  \"trace_limit\": " << trace_limit_;

    if (includeMemory) {
        o << ",\n  \"memory\": {\n";
        const std::array<u8,0x10000>& pr = bus.rom();
        const std::array<u8,0x400>& vr = bus.videoRam();
        const std::array<u8,0x400>& cr = bus.colorRam();
        const std::array<u8,0x7F0>& wr = bus.workRam();
        const std::array<u8,0x10>& sr = bus.spriteRam();
        const std::array<u8,0x10>& sc = bus.spriteCoords();
        o << "    \"program_rom_hex\": \"";
        for (std::size_t i=0;i<pr.size();++i) o << hex2(pr[i]);
        o << "\",\n    \"video_ram_hex\": \"";
        for (std::size_t i=0;i<vr.size();++i) o << hex2(vr[i]);
        o << "\",\n    \"color_ram_hex\": \"";
        for (std::size_t i=0;i<cr.size();++i) o << hex2(cr[i]);
        o << "\",\n    \"work_ram_hex\": \"";
        for (std::size_t i=0;i<wr.size();++i) o << hex2(wr[i]);
        o << "\",\n    \"sprite_ram_hex\": \"";
        for (std::size_t i=0;i<sr.size();++i) o << hex2(sr[i]);
        o << "\",\n    \"sprite_coords_hex\": \"";
        for (std::size_t i=0;i<sc.size();++i) o << hex2(sc[i]);
        o << "\",\n    \"graphics_rom_hex\": \"";
        const std::vector<u8> gfx = emulator_->romSet().assembledGraphicsROM();
        for (std::size_t i=0;i<gfx.size();++i) o << hex2(gfx[i]);
        o << "\",\n    \"palette_prom_hex\": \"";
        { const std::vector<u8> d=emulator_->romSet().assembledPalettePROM(); for(std::size_t i=0;i<d.size();++i)o<<hex2(d[i]); }
        o << "\",\n    \"color_lookup_prom_hex\": \"";
        if (emulator_->romSet().colorLookupProm()) { const std::vector<u8>& d=emulator_->romSet().colorLookupProm()->data; for(std::size_t i=0;i<d.size();++i)o<<hex2(d[i]); }
        o << "\",\n    \"waveform_prom_hex\": \"";
        if (emulator_->romSet().waveformProm()) { const std::vector<u8>& d=emulator_->romSet().waveformProm()->data; for(std::size_t i=0;i<d.size();++i)o<<hex2(d[i]); }
        o << "\",\n    \"timing_prom_hex\": \"";
        if (emulator_->romSet().timingProm()) { const std::vector<u8>& d=emulator_->romSet().timingProm()->data; for(std::size_t i=0;i<d.size();++i)o<<hex2(d[i]); }
        o << "\",\n    \"framebuffer_argb_hex\": \"";
        const std::vector<u32>& fb = emulator_->video().framebuffer();
        for (std::size_t i=0;i<fb.size();++i) { o << std::hex << std::uppercase << std::setw(8) << std::setfill('0') << fb[i] << std::dec; }
        o << "\",\n    \"raw_framebuffer_argb_hex\": \"";
        const std::vector<u32>& rawfb = emulator_->video().rawFramebuffer();
        for (std::size_t i=0;i<rawfb.size();++i) { o << std::hex << std::uppercase << std::setw(8) << std::setfill('0') << rawfb[i] << std::dec; }
        o << "\",\n    \"captured_audio_s16le_hex\": \"";
        const std::vector<s16>& audioSamples = emulator_->audio().pendingSamples();
        for (std::size_t i=0;i<audioSamples.size();++i) { const u16 v=static_cast<u16>(audioSamples[i]); o << hex2(static_cast<u8>(v & 0xff)) << hex2(static_cast<u8>(v >> 8)); }
        o << "\"\n  }";
    }
    o << "\n}\n";
    return o.str();
}

bool InspectionHub::writeSnapshot(const std::string& path, bool includeMemory, std::string& error) const {
    std::ofstream out(path.c_str(), std::ios::binary);
    if (!out) { error = "Unable to open snapshot file for writing."; return false; }
    out << snapshotJson(includeMemory);
    if (!out.good()) { error = "Failed while writing snapshot file."; return false; }
    return true;
}

std::string InspectionHub::traceJson() const {
    std::ostringstream o;
    o << "{\n  \"schema\": \"board_jrpacman.trace\",\n  \"schema_version\": 1,\n  \"events\": [\n";
    for (std::size_t i = 0; i < trace_.size(); ++i) {
        const TraceEvent& e = trace_[i];
        o << "    {\"sequence\":" << e.sequence
          << ",\"type\":\"" << traceTypeName(e.type) << "\""
          << ",\"machine_cycle\":" << e.machine_cycle
          << ",\"address\":\"" << hex4(e.address) << "\""
          << ",\"value\":\"" << hex2(e.value) << "\""
          << ",\"cycles\":" << e.cycles;
        if (e.type == TraceEvent::MemoryRead || e.type == TraceEvent::MemoryWrite)
            o << ",\"region\":\"" << mappedRegionName(e.address, e.type) << "\"";
        if (e.type == TraceEvent::InputChange)
            o << ",\"control\":\"" << inputControlName(e.address) << "\"";
        o << ",\"text\":\"" << jsonEscape(e.text) << "\"}";
        if (i + 1 != trace_.size()) o << ',';
        o << '\n';
    }
    o << "  ]\n}\n";
    return o.str();
}

std::string InspectionHub::traceSinceJson(u64 afterSequence) const {
    std::ostringstream o;
    o << "{\n  \"schema\": \"board_jrpacman.trace_delta\",\n  \"schema_version\": 1,\n  \"after_sequence\": " << afterSequence
      << ",\n  \"latest_sequence\": " << sequence_
      << ",\n  \"oldest_available_sequence\": ";
    if (trace_.empty()) o << "null"; else o << trace_.front().sequence;
    o << ",\n  \"truncated_before_requested_sequence\": ";
    const bool truncated = !trace_.empty() && afterSequence + 1 < trace_.front().sequence;
    o << (truncated ? "true" : "false") << ",\n  \"events\": [\n";
    bool first = true;
    for (std::size_t i = 0; i < trace_.size(); ++i) {
        const TraceEvent& e = trace_[i];
        if (e.sequence <= afterSequence) continue;
        if (!first) o << ",\n";
        first = false;
        o << "    {\"sequence\":" << e.sequence
          << ",\"type\":\"" << traceTypeName(e.type) << "\""
          << ",\"machine_cycle\":" << e.machine_cycle
          << ",\"address\":\"" << hex4(e.address) << "\""
          << ",\"value\":\"" << hex2(e.value) << "\""
          << ",\"cycles\":" << e.cycles;
        if (e.type == TraceEvent::MemoryRead || e.type == TraceEvent::MemoryWrite)
            o << ",\"region\":\"" << mappedRegionName(e.address, e.type) << "\"";
        if (e.type == TraceEvent::InputChange)
            o << ",\"control\":\"" << inputControlName(e.address) << "\"";
        o << ",\"text\":\"" << jsonEscape(e.text) << "\"}";
    }
    if (!first) o << '\n';
    o << "  ]\n}\n";
    return o.str();
}

bool InspectionHub::writeTrace(const std::string& path, std::string& error) const {
    std::ofstream out(path.c_str(), std::ios::binary);
    if (!out) { error = "Unable to open trace file for writing."; return false; }
    out << traceJson();
    if (!out.good()) { error = "Failed while writing trace file."; return false; }
    return true;
}

} // namespace board_jrpacman
