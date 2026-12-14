#include "AIProtocol.h"
#include "../core/Emulator.h"
#include "../core/Timing.h"
#include "../debug/InspectionHub.h"
#include "../debug/TestingAPI.h"
#include "../rom/RomSet.h"
#include "../video/PacmanVideo.h"
#include <algorithm>
#include <cerrno>
#include <cctype>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <limits>
#include <map>
#include <sstream>
#include <vector>

namespace board_jrpacman {

namespace {

std::size_t valueStart(const std::string& line, const std::string& key) {
    const std::string needle = "\"" + key + "\"";
    std::size_t pos = line.find(needle);
    if (pos == std::string::npos) return std::string::npos;
    pos = line.find(':', pos + needle.size());
    if (pos == std::string::npos) return std::string::npos;
    ++pos;
    while (pos < line.size() && std::isspace(static_cast<unsigned char>(line[pos]))) ++pos;
    return pos;
}

bool parseJsonStringAt(const std::string& line, std::size_t pos, std::string& value) {
    if (pos >= line.size() || line[pos] != '"') return false;
    ++pos;
    value.clear();
    while (pos < line.size()) {
        const char c = line[pos++];
        if (c == '"') return true;
        if (c != '\\') { value += c; continue; }
        if (pos >= line.size()) return false;
        const char e = line[pos++];
        switch (e) {
            case '"': value += '"'; break;
            case '\\': value += '\\'; break;
            case '/': value += '/'; break;
            case 'b': value += '\b'; break;
            case 'f': value += '\f'; break;
            case 'n': value += '\n'; break;
            case 'r': value += '\r'; break;
            case 't': value += '\t'; break;
            default: return false; // \u escapes are intentionally unnecessary for command names/paths.
        }
    }
    return false;
}

bool parseUnsignedText(const std::string& text, u64& value) {
    if (text.empty() || text[0] == '-') return false;
    int base = 10;
    const char* start = text.c_str();
    if (text.size() > 2 && text[0] == '0' && (text[1] == 'x' || text[1] == 'X')) base = 16;
    char* end = 0;
    errno = 0;
    const unsigned long long parsed = std::strtoull(start, &end, base);
    if (errno != 0 || end == start || !end || *end != '\0') return false;
    value = static_cast<u64>(parsed);
    return true;
}

u64 bytesFnv1a(const u8* data, std::size_t size, u64 seed = 1469598103934665603ULL) {
    u64 h = seed;
    const u64 prime = 1099511628211ULL;
    for (std::size_t i = 0; i < size; ++i) { h ^= data[i]; h *= prime; }
    return h;
}

u64 framebufferFnv1a(const std::vector<u32>& fb) {
    u64 h = 1469598103934665603ULL;
    const u64 prime = 1099511628211ULL;
    for (std::size_t i = 0; i < fb.size(); ++i) {
        const u8 rgb[3] = {
            static_cast<u8>((fb[i] >> 16) & 0xff),
            static_cast<u8>((fb[i] >> 8) & 0xff),
            static_cast<u8>(fb[i] & 0xff)
        };
        for (int c = 0; c < 3; ++c) { h ^= rgb[c]; h *= prime; }
    }
    return h;
}

std::string hex64(u64 value) {
    std::ostringstream o;
    o << std::hex << std::uppercase << std::setw(16) << std::setfill('0') << value;
    return o.str();
}

int tileIndexForRaw(int col, int row) {
    // Jr. Pac-Man's 36x54 tilemap mapper.
    const int r = (row + 2) & 0x3f;
    const int c = (col + 62) & 0x3f; // unsigned equivalent of col - 2
    if (c & 0x20) {
        if (r & 0x20) return 0x77f;
        return r + (((c & 3) | 0x38) << 5);
    }
    return c + (r << 5);
}

u8 jrVideoByte(int index, const std::array<u8,0x400>& lo, const std::array<u8,0x400>& hi) {
    index &= 0x7ff;
    return index < 0x400 ? lo[static_cast<std::size_t>(index)]
                         : hi[static_cast<std::size_t>(index - 0x400)];
}

} // namespace

AIProtocol::AIProtocol()
    : emulator_(0), have_writable_ram_baseline_(false), last_observed_trace_sequence_(0), last_audio_sample_cursor_(0) {
    writable_ram_baseline_.fill(0);
}

void AIProtocol::attach(Emulator* emulator) {
    emulator_ = emulator;
    // Event-level trace remains active because those events are unconditional.
    // High-volume bus/instruction channels are opt-in for research sessions.
    if (emulator_) {
        emulator_->inspection().setTraceReads(false);
        emulator_->inspection().setTraceWrites(false);
        emulator_->inspection().setTraceInstructions(false);
    }
    resetBaselines();
}

std::string AIProtocol::jsonEscape(const std::string& value) {
    std::ostringstream o;
    for (std::size_t i = 0; i < value.size(); ++i) {
        const unsigned char c = static_cast<unsigned char>(value[i]);
        switch (c) {
            case '"': o << "\\\""; break;
            case '\\': o << "\\\\"; break;
            case '\b': o << "\\b"; break;
            case '\f': o << "\\f"; break;
            case '\n': o << "\\n"; break;
            case '\r': o << "\\r"; break;
            case '\t': o << "\\t"; break;
            default:
                if (c < 0x20) {
                    o << "\\u" << std::hex << std::setw(4) << std::setfill('0') << static_cast<unsigned>(c) << std::dec;
                } else o << static_cast<char>(c);
        }
    }
    return o.str();
}

std::string AIProtocol::compactJson(const std::string& value) {
    std::string out;
    out.reserve(value.size());
    bool inString = false;
    bool escape = false;
    for (std::size_t i = 0; i < value.size(); ++i) {
        const char c = value[i];
        if (inString) {
            out += c;
            if (escape) escape = false;
            else if (c == '\\') escape = true;
            else if (c == '"') inString = false;
        } else {
            if (c == '"') { inString = true; out += c; }
            else if (!std::isspace(static_cast<unsigned char>(c))) out += c;
        }
    }
    return out;
}

std::string AIProtocol::hex2(u8 value) {
    std::ostringstream o;
    o << std::hex << std::uppercase << std::setw(2) << std::setfill('0') << static_cast<unsigned>(value);
    return o.str();
}

std::string AIProtocol::hex4(u16 value) {
    std::ostringstream o;
    o << std::hex << std::uppercase << std::setw(4) << std::setfill('0') << static_cast<unsigned>(value);
    return o.str();
}

bool AIProtocol::extractString(const std::string& line, const std::string& key, std::string& value) {
    const std::size_t pos = valueStart(line, key);
    return pos != std::string::npos && parseJsonStringAt(line, pos, value);
}

bool AIProtocol::extractBool(const std::string& line, const std::string& key, bool& value) {
    const std::size_t pos = valueStart(line, key);
    if (pos == std::string::npos) return false;
    if (line.compare(pos, 4, "true") == 0) { value = true; return true; }
    if (line.compare(pos, 5, "false") == 0) { value = false; return true; }
    return false;
}

bool AIProtocol::extractU64(const std::string& line, const std::string& key, u64& value) {
    const std::size_t pos = valueStart(line, key);
    if (pos == std::string::npos) return false;
    if (pos < line.size() && line[pos] == '"') {
        std::string text;
        return parseJsonStringAt(line, pos, text) && parseUnsignedText(text, value);
    }
    std::size_t end = pos;
    while (end < line.size() && (std::isalnum(static_cast<unsigned char>(line[end])) || line[end] == 'x' || line[end] == 'X')) ++end;
    return parseUnsignedText(line.substr(pos, end - pos), value);
}

bool AIProtocol::extractOptionalId(const std::string& line, std::string& id) {
    if (extractString(line, "id", id)) return true;
    u64 n = 0;
    if (extractU64(line, "id", n)) { id = std::to_string(n); return true; }
    id.clear();
    return false;
}

bool AIProtocol::parseControl(const std::string& input, int& control) {
    std::string n;
    for (std::size_t i = 0; i < input.size(); ++i)
        n += static_cast<char>(std::tolower(static_cast<unsigned char>(input[i])));
    static const char* names[] = {
        "p1up","p1down","p1left","p1right","p2up","p2down","p2left","p2right",
        "coin1","coin2","start1","start2","coin3","servicetest","rackadvance","cocktailcabinet"
    };
    for (int i = 0; i < 16; ++i) if (n == names[i]) { control = i; return true; }
    // Backward compatibility with the original Pac-Man-derived automation API.
    if (n == "service1") { control = static_cast<int>(TestControl::Coin3); return true; }
    return false;
}

std::string AIProtocol::okResponse(const std::string& id, const std::string& fields) const {
    std::ostringstream o;
    o << "{\"ok\":true,\"id\":";
    if (id.empty()) o << "null"; else o << "\"" << jsonEscape(id) << "\"";
    if (!fields.empty()) o << ',' << fields;
    o << '}';
    return o.str();
}

std::string AIProtocol::errorResponse(const std::string& id, const std::string& code, const std::string& message) const {
    std::ostringstream o;
    o << "{\"ok\":false,\"id\":";
    if (id.empty()) o << "null"; else o << "\"" << jsonEscape(id) << "\"";
    o << ",\"error\":{\"code\":\"" << jsonEscape(code) << "\",\"message\":\"" << jsonEscape(message) << "\"}}";
    return o.str();
}

void AIProtocol::captureWritableRamBaseline() {
    if (!emulator_) return;
    for (std::size_t i = 0; i < writable_ram_baseline_.size(); ++i)
        writable_ram_baseline_[i] = emulator_->testing().peekMemory(static_cast<u16>(0x4000u + i));
    have_writable_ram_baseline_ = true;
}

void AIProtocol::resetBaselines() {
    last_observed_trace_sequence_ = emulator_ ? emulator_->inspection().latestSequence() : 0;
    last_audio_sample_cursor_ = emulator_ ? emulator_->audio().samplesGenerated() : 0;
    have_writable_ram_baseline_ = false;
    if (emulator_) captureWritableRamBaseline();
}

std::string AIProtocol::memoryDeltaJson(bool updateBaseline) {
    if (!emulator_) return "[]";
    if (!have_writable_ram_baseline_) captureWritableRamBaseline();

    struct Change { std::size_t index; u8 oldValue; u8 newValue; };
    std::vector<Change> changes;
    changes.reserve(256);
    for (std::size_t i = 0; i < writable_ram_baseline_.size(); ++i) {
        const u8 now = emulator_->testing().peekMemory(static_cast<u16>(0x4000u + i));
        if (now == writable_ram_baseline_[i]) continue;
        Change c = {i, writable_ram_baseline_[i], now};
        changes.push_back(c);
        if (updateBaseline) writable_ram_baseline_[i] = now;
    }

    // Consecutive changes are packed into exact old/new byte runs. This is far
    // smaller than one JSON object per byte when Jr. Pac-Man clears or redraws RAM.
    std::ostringstream o;
    o << '[';
    std::size_t pos = 0;
    bool firstRun = true;
    while (pos < changes.size()) {
        const std::size_t begin = pos;
        std::size_t end = begin + 1;
        while (end < changes.size() && changes[end].index == changes[end - 1].index + 1 && end - begin < 512) ++end;
        if (!firstRun) o << ',';
        firstRun = false;
        const u16 startAddress = static_cast<u16>(0x4000u + changes[begin].index);
        o << "{\"start\":\"" << hex4(startAddress) << "\",\"length\":" << (end - begin)
          << ",\"old_hex\":\"";
        for (std::size_t i = begin; i < end; ++i) o << hex2(changes[i].oldValue);
        o << "\",\"new_hex\":\"";
        for (std::size_t i = begin; i < end; ++i) o << hex2(changes[i].newValue);
        o << "\"}";
        pos = end;
    }
    o << ']';
    return o.str();
}

std::string AIProtocol::memoryHex(u16 address, std::size_t length) const {
    std::ostringstream o;
    for (std::size_t i = 0; i < length; ++i) {
        const u16 a = static_cast<u16>(address + static_cast<u16>(i));
        o << hex2(emulator_->testing().peekMemory(a));
    }
    return o.str();
}

std::string AIProtocol::traceSinceJson(u64 afterSequence) const {
    return emulator_ ? compactJson(emulator_->inspection().traceSinceJson(afterSequence)) : "{\"events\":[]}";
}

std::string AIProtocol::summaryJson() const {
    if (!emulator_) return "{}";
    const Z80Registers& r = emulator_->cpu().registers();
    std::ostringstream o;
    o << "{\"frame\":" << emulator_->frameCounter()
      << ",\"machine_cycle\":" << emulator_->machineCycle()
      << ",\"cpu\":{\"PC\":\"" << hex4(r.pc) << "\",\"SP\":\"" << hex4(r.sp)
      << "\",\"AF\":\"" << hex4(r.af) << "\",\"BC\":\"" << hex4(r.bc)
      << "\",\"DE\":\"" << hex4(r.de) << "\",\"HL\":\"" << hex4(r.hl)
      << "\",\"instructions\":" << emulator_->cpu().instructionsExecuted() << "}"
      << ",\"beam\":{\"scanline\":" << emulator_->currentScanline()
      << ",\"horizontal_pixel\":" << emulator_->horizontalPixel()
      << ",\"vblank\":" << (emulator_->vblankActive() ? "true" : "false") << "}"
      << ",\"ports\":{\"IN0\":\"" << hex2(emulator_->input().readIN0())
      << "\",\"IN1\":\"" << hex2(emulator_->input().readIN1())
      << "\",\"DSW1\":\"" << hex2(emulator_->input().readDSW1())
      << "\",\"DSW2\":\"" << hex2(emulator_->input().readDSW2()) << "\"}"
      << ",\"framebuffer_fnv1a64\":\"" << hex64(framebufferFnv1a(emulator_->video().framebuffer())) << "\"";
    u64 ramHash = 1469598103934665603ULL;
    const std::array<u8,0x400>& vr = emulator_->bus().videoRam();
    const std::array<u8,0x400>& cr = emulator_->bus().colorRam();
    const std::array<u8,0x7F0>& wr = emulator_->bus().workRam();
    const std::array<u8,0x10>& sr = emulator_->bus().spriteRam();
    const std::array<u8,0x10>& sc = emulator_->bus().spriteCoords();
    ramHash = bytesFnv1a(vr.data(), vr.size(), ramHash);
    ramHash = bytesFnv1a(cr.data(), cr.size(), ramHash);
    ramHash = bytesFnv1a(wr.data(), wr.size(), ramHash);
    ramHash = bytesFnv1a(sr.data(), sr.size(), ramHash);
    ramHash = bytesFnv1a(sc.data(), sc.size(), ramHash);
    o << ",\"ram_fnv1a64\":\"" << hex64(ramHash) << "\""
      << ",\"audio_samples_generated\":" << emulator_->audio().samplesGenerated()
      << ",\"trace_sequence\":" << emulator_->inspection().latestSequence() << '}';
    return o.str();
}

std::string AIProtocol::framebufferJson(bool raw) const {
    if (!emulator_) return "{}";
    const std::vector<u32>& fb = raw ? emulator_->video().rawFramebuffer() : emulator_->video().framebuffer();
    const int width = raw ? PacmanVideo::RawWidth : PacmanVideo::NativeWidth;
    const int height = raw ? PacmanVideo::RawHeight : PacmanVideo::NativeHeight;
    std::ostringstream o;
    o << "{\"width\":" << width << ",\"height\":" << height
      << ",\"orientation\":\"" << (raw ? "board_raw" : "cabinet_ROT90") << "\""
      << ",\"format\":\"RRGGBB_hex_row_major\",\"fnv1a64\":\"" << hex64(framebufferFnv1a(fb))
      << "\",\"rgb_hex\":\"";
    for (std::size_t i = 0; i < fb.size(); ++i) {
        o << hex2(static_cast<u8>((fb[i] >> 16) & 0xff))
          << hex2(static_cast<u8>((fb[i] >> 8) & 0xff))
          << hex2(static_cast<u8>(fb[i] & 0xff));
    }
    o << "\"}";
    return o.str();
}

std::string AIProtocol::audioSinceJson(u64 afterSample, u64& nextSample) const {
    if (!emulator_) { nextSample = afterSample; return "{}"; }
    const PacmanAudio& audio = emulator_->audio();
    const u64 base = audio.capturedSampleBaseIndex();
    const u64 generated = audio.samplesGenerated();
    u64 clamped = afterSample;
    if (clamped < base) clamped = base;
    if (clamped > generated) clamped = generated;
    std::vector<s16> samples;
    audio.copySamplesSince(afterSample, samples, nextSample);
    std::ostringstream o;
    o << "{\"sample_rate_hz\":" << PacmanTiming::AudioSampleRateHz
      << ",\"requested_after_sample\":" << afterSample
      << ",\"captured_base_sample\":" << base
      << ",\"clamped_start_sample\":" << clamped
      << ",\"next_sample\":" << nextSample
      << ",\"sample_count\":" << samples.size()
      << ",\"format\":\"signed_16_bit_little_endian_hex\",\"s16le_hex\":\"";
    for (std::size_t i = 0; i < samples.size(); ++i) {
        const u16 v = static_cast<u16>(samples[i]);
        o << hex2(static_cast<u8>(v & 0xff)) << hex2(static_cast<u8>(v >> 8));
    }
    o << "\"}";
    return o.str();
}

std::string AIProtocol::screenTilesJson() const {
    if (!emulator_) return "{}";
    const std::array<u8,0x400>& lo = emulator_->bus().videoRam();
    const std::array<u8,0x400>& hi = emulator_->bus().colorRam();
    const PacmanVideo& video = emulator_->video();
    const bool flip = video.flipScreen();
    const int scrollPixels = static_cast<int>(video.scroll());
    std::ostringstream o;
    o << "{\"width_tiles\":28,\"height_tiles\":36,\"orientation\":\"cabinet_ROT90\",\"flip_screen\":" << (flip ? "true" : "false")
      << ",\"scroll_pixels\":" << scrollPixels << ',';
    o << "\"note\":\"Background tile source view. Jr. Pac-Man scroll is pixel-granular; tile rows report the source tile intersecting each 8-pixel cabinet cell, while scroll_pixels reports the sub-tile phase. Sprites are separately decoded in state.video.sprites.\",";
    o << "\"tile_codes\":[";
    for (int y = 0; y < 36; ++y) {
        if (y) o << ',';
        o << '[';
        for (int x = 0; x < 28; ++x) {
            if (x) o << ',';
            const int physicalRawCol = y;
            const int physicalRawRow = 27 - x;
            const int logicalCol = flip ? (35 - physicalRawCol) : physicalRawCol;
            int logicalPixelY = (flip ? (27 - physicalRawRow) : physicalRawRow) * 8;
            if (logicalCol >= 2 && logicalCol < 34) logicalPixelY = (logicalPixelY + scrollPixels) % (54 * 8);
            const int index = tileIndexForRaw(logicalCol, logicalPixelY >> 3);
            const unsigned code = static_cast<unsigned>(jrVideoByte(index, lo, hi)) | (video.charBank() ? 0x100u : 0u);
            o << code;
        }
        o << ']';
    }
    o << "],\"colors\":[";
    for (int y = 0; y < 36; ++y) {
        if (y) o << ',';
        o << '[';
        for (int x = 0; x < 28; ++x) {
            if (x) o << ',';
            const int physicalRawCol = y;
            const int physicalRawRow = 27 - x;
            const int logicalCol = flip ? (35 - physicalRawCol) : physicalRawCol;
            int logicalPixelY = (flip ? (27 - physicalRawRow) : physicalRawRow) * 8;
            if (logicalCol >= 2 && logicalCol < 34) logicalPixelY = (logicalPixelY + scrollPixels) % (54 * 8);
            const int index = tileIndexForRaw(logicalCol, logicalPixelY >> 3);
            const int colorIndex = index < 1792 ? (index & 0x1f) : (index + 0x80);
            const unsigned color = static_cast<unsigned>(jrVideoByte(colorIndex, lo, hi) & 0x1f) |
                                   (video.colorTableBank() ? 0x20u : 0u) |
                                   (video.paletteBank() ? 0x40u : 0u);
            o << color;
        }
        o << ']';
    }
    o << "],\"address_mapping\":\"Jr. Pac-Man 36x54 mapper with center columns 2..33 vertically scrolled, then cabinet ROT90.\"}";
    return o.str();
}

std::string AIProtocol::machineDescriptionJson() const {
    std::ostringstream o;
    o << "{\"protocol\":{\"name\":\"board_jrpacman-ai-jsonl\",\"version\":1,\"transport\":\"stdin_stdout_one_json_object_per_line\"},";
    o << "\"emulator\":{\"purpose\":\"Bally/Midway Jr. Pac-Man arcade board\",\"state_schema_version\":2,\"deterministic\":true,\"external_libraries_required_for_ai_mode\":false},";
    o << "\"timing\":{\"master_clock_hz\":" << PacmanTiming::MasterClockHz
      << ",\"cpu_clock_hz\":" << PacmanTiming::CpuClockHz
      << ",\"pixel_clock_hz\":" << PacmanTiming::PixelClockHz
      << ",\"wsg_clock_hz\":" << PacmanTiming::WsgClockHz
      << ",\"audio_sample_rate_hz\":" << PacmanTiming::AudioSampleRateHz
      << ",\"cpu_cycles_per_frame\":" << PacmanTiming::CpuCyclesPerFrame
      << ",\"horizontal_total\":" << PacmanTiming::HorizontalTotal
      << ",\"vertical_total\":" << PacmanTiming::VerticalTotal << "},";
    o << "\"memory_map\":["
      << "{\"start\":\"0000\",\"end\":\"3FFF\",\"name\":\"program_rom_low\",\"access\":\"r\"},"
      << "{\"start\":\"4000\",\"end\":\"47FF\",\"name\":\"video_ram_2k\",\"access\":\"rw\"},"
      << "{\"start\":\"4800\",\"end\":\"4FEF\",\"name\":\"work_ram\",\"access\":\"rw\"},"
      << "{\"start\":\"4FF0\",\"end\":\"4FFF\",\"name\":\"sprite_attribute_ram\",\"access\":\"rw\"},"
      << "{\"start\":\"5000\",\"end\":\"503F\",\"name\":\"IN0\",\"access\":\"r\"},"
      << "{\"start\":\"5040\",\"end\":\"507F\",\"name\":\"IN1\",\"access\":\"r\"},"
      << "{\"start\":\"5080\",\"end\":\"50BF\",\"name\":\"DSW1\",\"access\":\"r\"},"
      << "{\"start\":\"8000\",\"end\":\"DFFF\",\"name\":\"program_rom_high\",\"access\":\"r\"},"
      << "{\"start\":\"5000\",\"end\":\"5007\",\"name\":\"output_latch_1\",\"access\":\"w\"},"
      << "{\"start\":\"5040\",\"end\":\"505F\",\"name\":\"namco_wsg_registers\",\"access\":\"w\"},"
      << "{\"start\":\"5060\",\"end\":\"506F\",\"name\":\"sprite_coordinates\",\"access\":\"w\"},"
      << "{\"start\":\"5070\",\"end\":\"5077\",\"name\":\"video_latch_2\",\"access\":\"w\"},"
      << "{\"start\":\"5080\",\"end\":\"5080\",\"name\":\"playfield_scroll\",\"access\":\"w\"},"
      << "{\"start\":\"50C0\",\"end\":\"50C0\",\"name\":\"watchdog_pet\",\"access\":\"w\"}" << "],";
    o << "\"output_latch_bits\":{\"0\":\"irq_enable\",\"1\":\"sound_enable\",\"2\":\"unconnected\",\"3\":\"flip_screen\",\"4\":\"unconnected\",\"5\":\"unconnected\",\"6\":\"unconnected\",\"7\":\"coin_counter_pulse\"},";
    o << "\"video_latch_bits\":{\"0\":\"palette_bank\",\"1\":\"colortable_bank\",\"2\":\"unconnected\",\"3\":\"background_priority\",\"4\":\"char_bank\",\"5\":\"sprite_bank\",\"6\":\"unconnected\",\"7\":\"unconnected\"},";
    o << "\"io_map\":{\"write_low_byte_00\":\"interrupt_vector_latch\",\"reads\":\"0xFF\"},";
    o << "\"input_ports\":{\"electrical_polarity\":\"active_low\","
      << "\"IN0_bits\":{\"0\":\"P1Up\",\"1\":\"P1Left\",\"2\":\"P1Right\",\"3\":\"P1Down\",\"4\":\"RackAdvance\",\"5\":\"Coin1\",\"6\":\"Coin2\",\"7\":\"Coin3\"},"
      << "\"IN1_bits\":{\"0\":\"P2Up\",\"1\":\"P2Left\",\"2\":\"P2Right\",\"3\":\"P2Down\",\"4\":\"ServiceTest\",\"5\":\"Start1\",\"6\":\"Start2\",\"7\":\"CocktailCabinet\"},"
      << "\"controls\":[\"P1Up\",\"P1Down\",\"P1Left\",\"P1Right\",\"P2Up\",\"P2Down\",\"P2Left\",\"P2Right\",\"Coin1\",\"Coin2\",\"Start1\",\"Start2\",\"Coin3\",\"ServiceTest\",\"RackAdvance\",\"CocktailCabinet\"]},";
    o << "\"video\":{\"cabinet_width\":224,\"cabinet_height\":288,\"raw_width\":288,\"raw_height\":224,\"tile_size\":8,\"sprite_size\":16,\"cabinet_transform\":\"ROT90_clockwise\"},";
    o << "\"commands\":["
      << "\"hello\",\"describe\",\"state\",\"observe\",\"step_instruction\",\"step_frame\","
      << "\"run_until_pc\",\"run_until_memory_change\",\"peek\",\"poke\",\"set_register\",\"control\",\"release_controls\",\"schedule_control\","
      << "\"clear_scheduled_controls\",\"dips\",\"trace_config\",\"trace_since\",\"clear_trace\","
      << "\"framebuffer\",\"screen_tiles\",\"audio_since\","
      << "\"checkpoint_save\",\"checkpoint_load\",\"checkpoint_list\",\"checkpoint_delete\",\"checkpoint_clear\","
      << "\"reset\",\"power_cycle\",\"quit\"],";
    o << "\"research_guidance\":{\"preferred_loop\":\"observe -> action/control -> step/run_until -> observe\","
      << "\"memory_delta_scope\":\"Jr. Pac-Man writable RAM at 0x4000-0x4FFF; consecutive changes are old_hex/new_hex runs\","
      << "\"checkpoint_scope\":\"up to 16 named in-memory exact mutable-machine checkpoints for branch experiments; trace history is cleared on restore and immutable ROM/PROM devices remain installed\","
      << "\"warning\":\"poke and register mutation are research/debug operations and can create states impossible on physical hardware\"}";
    if (emulator_ && emulator_->romLoaded()) {
        o << ",\"rom_files\":[";
        bool first = true;
        const std::map<std::string,RomFile>& files = emulator_->romSet().files();
        for (std::map<std::string,RomFile>::const_iterator it = files.begin(); it != files.end(); ++it) {
            if (!first) o << ',';
            first = false;
            o << "{\"name\":\"" << jsonEscape(it->second.name) << "\",\"size\":" << it->second.data.size()
              << ",\"crc32\":\"" << std::hex << std::uppercase << std::setw(8) << std::setfill('0') << it->second.crc32 << std::dec << "\"}";
        }
        o << ']';
    }
    o << '}';
    return o.str();
}

std::string AIProtocol::observeJson(bool includeTrace, bool includeMemoryDelta) {
    if (!emulator_) return "{}";
    std::ostringstream o;
    o << "{\"summary\":" << summaryJson()
      << ",\"state\":" << compactJson(emulator_->testing().stateJson(false));
    if (includeMemoryDelta) o << ",\"memory_delta\":" << memoryDeltaJson(true);
    if (includeTrace) {
        const u64 newest = emulator_->inspection().latestSequence();
        o << ",\"trace_since_last_observation\":" << traceSinceJson(last_observed_trace_sequence_);
        last_observed_trace_sequence_ = newest;
    }
    const Z80Registers& r = emulator_->cpu().registers();
    const u16 pcStart = static_cast<u16>(r.pc - 8);
    const u16 spStart = r.sp;
    o << ",\"context\":{\"pc_window_start\":\"" << hex4(pcStart)
      << "\",\"pc_window_hex\":\"" << memoryHex(pcStart, 32)
      << "\",\"stack_start\":\"" << hex4(spStart)
      << "\",\"stack_hex\":\"" << memoryHex(spStart, 32) << "\"}}";
    return o.str();
}

std::string AIProtocol::handleLine(const std::string& line, bool& shouldQuit) {
    shouldQuit = false;
    std::string id;
    extractOptionalId(line, id);
    if (!emulator_) return errorResponse(id, "not_attached", "AI protocol is not attached to an emulator.");

    std::string cmd;
    if (!extractString(line, "cmd", cmd)) return errorResponse(id, "bad_request", "Request must contain a string 'cmd'.");
    std::string lower;
    for (std::size_t i = 0; i < cmd.size(); ++i) lower += static_cast<char>(std::tolower(static_cast<unsigned char>(cmd[i])));

    if (lower == "hello") {
        return okResponse(id, "\"protocol\":\"board_jrpacman-ai-jsonl\",\"version\":1,\"state_schema_version\":2,\"deterministic\":true,\"rom_loaded\":" + std::string(emulator_->romLoaded() ? "true" : "false") + ",\"hint\":\"Send {\\\"cmd\\\":\\\"describe\\\"} for the machine/command manifest.\"");
    }
    if (lower == "describe") return okResponse(id, "\"description\":" + machineDescriptionJson());
    if (lower == "state") {
        bool memory = false;
        extractBool(line, "memory", memory);
        return okResponse(id, "\"state\":" + compactJson(emulator_->testing().stateJson(memory)));
    }
    if (lower == "observe") {
        bool trace = true, delta = true;
        extractBool(line, "trace", trace);
        extractBool(line, "memory_delta", delta);
        return okResponse(id, "\"observation\":" + observeJson(trace, delta));
    }
    if (lower == "step_instruction") {
        u64 count = 1;
        extractU64(line, "count", count);
        if (count > 10000000ULL) return errorResponse(id, "range", "count exceeds 10,000,000 instruction safety limit.");
        u64 executed = 0;
        for (; executed < count; ++executed) if (emulator_->testing().stepInstruction() <= 0) break;
        return okResponse(id, "\"executed\":" + std::to_string(executed) + ",\"summary\":" + summaryJson());
    }
    if (lower == "step_frame") {
        u64 count = 1;
        extractU64(line, "count", count);
        if (count > 1000000ULL) return errorResponse(id, "range", "count exceeds 1,000,000 frame safety limit.");
        emulator_->runFrames(count);
        return okResponse(id, "\"frames_requested\":" + std::to_string(count) + ",\"summary\":" + summaryJson());
    }
    if (lower == "run_until_pc") {
        u64 target = 0, maxInstructions = 1000000;
        if (!extractU64(line, "pc", target) || target > 0xffff) return errorResponse(id, "bad_pc", "pc must be a 16-bit integer or hex string such as '0x1234'.");
        extractU64(line, "max_instructions", maxInstructions);
        if (maxInstructions > 10000000ULL) return errorResponse(id, "range", "max_instructions exceeds 10,000,000.");
        u64 executed = 0;
        bool hit = emulator_->cpu().registers().pc == static_cast<u16>(target);
        while (!hit && executed < maxInstructions) {
            if (emulator_->stepInstruction() <= 0) break;
            ++executed;
            hit = emulator_->cpu().registers().pc == static_cast<u16>(target);
        }
        return okResponse(id, "\"hit\":" + std::string(hit ? "true" : "false") + ",\"executed\":" + std::to_string(executed) + ",\"summary\":" + summaryJson());
    }
    if (lower == "run_until_memory_change") {
        u64 address = 0, length64 = 1, maxInstructions = 1000000;
        if (!extractU64(line, "address", address) || address > 0xffff) return errorResponse(id, "bad_address", "address must be a 16-bit integer or hex string.");
        extractU64(line, "length", length64);
        extractU64(line, "max_instructions", maxInstructions);
        if (length64 == 0 || length64 > 4096 || address + length64 > 0x10000ULL) return errorResponse(id, "range", "length must be 1..4096 and cannot wrap the address space.");
        if (maxInstructions > 10000000ULL) return errorResponse(id, "range", "max_instructions exceeds 10,000,000.");
        const std::size_t length = static_cast<std::size_t>(length64);
        std::vector<u8> before(length);
        for (std::size_t i = 0; i < length; ++i) before[i] = emulator_->testing().peekMemory(static_cast<u16>(address + i));
        u64 executed = 0;
        bool changed = false;
        u16 changedAddress = static_cast<u16>(address);
        u8 oldValue = before[0], newValue = before[0];
        while (!changed && executed < maxInstructions) {
            if (emulator_->stepInstruction() <= 0) break;
            ++executed;
            for (std::size_t i = 0; i < length; ++i) {
                const u8 now = emulator_->testing().peekMemory(static_cast<u16>(address + i));
                if (now != before[i]) {
                    changed = true;
                    changedAddress = static_cast<u16>(address + i);
                    oldValue = before[i]; newValue = now;
                    break;
                }
            }
        }
        std::ostringstream fields;
        fields << "\"changed\":" << (changed ? "true" : "false") << ",\"executed\":" << executed;
        if (changed) fields << ",\"change\":{\"address\":\"" << hex4(changedAddress) << "\",\"old\":\"" << hex2(oldValue) << "\",\"new\":\"" << hex2(newValue) << "\"}";
        fields << ",\"summary\":" << summaryJson();
        return okResponse(id, fields.str());
    }
    if (lower == "peek") {
        u64 address = 0, length64 = 1;
        if (!extractU64(line, "address", address) || address > 0xffff) return errorResponse(id, "bad_address", "address must be a 16-bit integer or hex string.");
        extractU64(line, "length", length64);
        if (length64 == 0 || length64 > 4096 || address + length64 > 0x10000ULL) return errorResponse(id, "range", "length must be 1..4096 and cannot wrap the address space.");
        return okResponse(id, "\"address\":\"" + hex4(static_cast<u16>(address)) + "\",\"length\":" + std::to_string(length64) + ",\"hex\":\"" + memoryHex(static_cast<u16>(address), static_cast<std::size_t>(length64)) + "\"");
    }
    if (lower == "poke") {
        u64 address = 0, value = 0;
        if (!extractU64(line, "address", address) || address > 0xffff) return errorResponse(id, "bad_address", "address must be a 16-bit integer or hex string.");
        if (!extractU64(line, "value", value) || value > 0xff) return errorResponse(id, "bad_value", "value must be an 8-bit integer or hex string.");
        emulator_->testing().pokeMemory(static_cast<u16>(address), static_cast<u8>(value));
        return okResponse(id, "\"summary\":" + summaryJson());
    }
    if (lower == "set_register") {
        std::string name;
        u64 value = 0;
        if (!extractString(line, "name", name) || !extractU64(line, "value", value))
            return errorResponse(id, "bad_register", "set_register requires string name and numeric/string value.");
        std::string n;
        for (std::size_t i=0;i<name.size();++i) { const char c=static_cast<char>(std::toupper(static_cast<unsigned char>(name[i]))); if (c!='_' && c!='-' && c!=' ') n+=c; }
        Z80Registers r = emulator_->testing().cpuRegisters();
        bool known = true;
        if (n=="AF" && value<=0xffff) r.af=static_cast<u16>(value);
        else if (n=="BC" && value<=0xffff) r.bc=static_cast<u16>(value);
        else if (n=="DE" && value<=0xffff) r.de=static_cast<u16>(value);
        else if (n=="HL" && value<=0xffff) r.hl=static_cast<u16>(value);
        else if ((n=="AFALT" || n=="AF'") && value<=0xffff) r.af_alt=static_cast<u16>(value);
        else if ((n=="BCALT" || n=="BC'") && value<=0xffff) r.bc_alt=static_cast<u16>(value);
        else if ((n=="DEALT" || n=="DE'") && value<=0xffff) r.de_alt=static_cast<u16>(value);
        else if ((n=="HLALT" || n=="HL'") && value<=0xffff) r.hl_alt=static_cast<u16>(value);
        else if (n=="IX" && value<=0xffff) r.ix=static_cast<u16>(value);
        else if (n=="IY" && value<=0xffff) r.iy=static_cast<u16>(value);
        else if (n=="SP" && value<=0xffff) r.sp=static_cast<u16>(value);
        else if (n=="PC" && value<=0xffff) r.pc=static_cast<u16>(value);
        else if (n=="I" && value<=0xff) r.i=static_cast<u8>(value);
        else if (n=="R" && value<=0xff) r.r=static_cast<u8>(value);
        else if (n=="IM" && value<=2) r.interrupt_mode=static_cast<u8>(value);
        else if (n=="IFF1" && value<=1) r.iff1=value!=0;
        else if (n=="IFF2" && value<=1) r.iff2=value!=0;
        else known = false;
        if (!known) return errorResponse(id, "bad_register", "unknown register or value out of range; valid names: AF BC DE HL AF_ALT BC_ALT DE_ALT HL_ALT IX IY SP PC I R IM IFF1 IFF2.");
        emulator_->testing().setCpuRegisters(r);
        return okResponse(id, "\"summary\":" + summaryJson());
    }
    if (lower == "control" || lower == "schedule_control") {
        std::string name;
        bool pressed = false;
        if (!extractString(line, "name", name)) return errorResponse(id, "bad_control", "name is required.");
        int control = -1;
        if (!parseControl(name, control)) return errorResponse(id, "bad_control", "unknown control name; use describe for valid names.");
        if (!extractBool(line, "pressed", pressed)) return errorResponse(id, "bad_control", "pressed must be true or false.");
        if (lower == "control") {
            emulator_->testing().setControl(static_cast<TestControl>(control), pressed);
            return okResponse(id, "\"summary\":" + summaryJson());
        }
        u64 cycle = 0;
        if (!extractU64(line, "cycle", cycle)) return errorResponse(id, "bad_cycle", "cycle is required.");
        if (!emulator_->testing().scheduleControlAtCycle(cycle, static_cast<TestControl>(control), pressed))
            return errorResponse(id, "schedule_failed", "cycle is before current machine time or could not be scheduled.");
        return okResponse(id, "\"scheduled_input_count\":" + std::to_string(emulator_->scheduledControlCount()) + ",\"next_cycle\":" + std::to_string(emulator_->nextScheduledControlCycle()));
    }
    if (lower == "release_controls") {
        emulator_->testing().releaseAllControls();
        return okResponse(id, "\"summary\":" + summaryJson());
    }
    if (lower == "clear_scheduled_controls") {
        emulator_->testing().clearScheduledControls();
        return okResponse(id, "\"scheduled_input_count\":0");
    }
    if (lower == "dips") {
        u64 dsw = 0;
        bool changed = false;
        if (extractU64(line, "dsw1", dsw)) {
            if (dsw > 0xff) return errorResponse(id, "bad_dip", "dsw1 must be 0..255.");
            emulator_->testing().setDip1(static_cast<u8>(dsw)); changed = true;
        }
        if (extractU64(line, "dsw2", dsw)) {
            if (dsw > 0xff) return errorResponse(id, "bad_dip", "dsw2 must be 0..255.");
            emulator_->testing().setDip2(static_cast<u8>(dsw)); changed = true;
        }
        if (!changed) return errorResponse(id, "bad_dip", "provide dsw1 and/or dsw2.");
        return okResponse(id, "\"summary\":" + summaryJson());
    }
    if (lower == "trace_config") {
        bool b = false;
        u64 limit = 0;
        if (extractBool(line, "instructions", b)) emulator_->testing().setInstructionTrace(b);
        if (extractBool(line, "reads", b)) emulator_->testing().setMemoryReadTrace(b);
        if (extractBool(line, "writes", b)) emulator_->testing().setMemoryWriteTrace(b);
        if (extractU64(line, "limit", limit)) {
            if (limit == 0 || limit > 5000000ULL) return errorResponse(id, "range", "trace limit must be 1..5,000,000.");
            emulator_->testing().setTraceLimit(static_cast<std::size_t>(limit));
        }
        const InspectionHub& h = emulator_->inspection();
        std::ostringstream f;
        f << "\"trace_config\":{\"instructions\":" << (h.traceInstructions() ? "true" : "false")
          << ",\"reads\":" << (h.traceReads() ? "true" : "false")
          << ",\"writes\":" << (h.traceWrites() ? "true" : "false")
          << ",\"limit\":" << h.traceLimit() << ",\"latest_sequence\":" << h.latestSequence() << '}';
        return okResponse(id, f.str());
    }
    if (lower == "trace_since") {
        u64 after = 0;
        extractU64(line, "after_sequence", after);
        return okResponse(id, "\"trace\":" + traceSinceJson(after) + ",\"latest_sequence\":" + std::to_string(emulator_->inspection().latestSequence()));
    }
    if (lower == "clear_trace") {
        emulator_->testing().clearTrace();
        last_observed_trace_sequence_ = 0;
        return okResponse(id, "\"latest_sequence\":0");
    }
    if (lower == "audio_since") {
        u64 after = last_audio_sample_cursor_;
        extractU64(line, "after_sample", after);
        u64 next = after;
        const std::string payload = audioSinceJson(after, next);
        bool update = true;
        extractBool(line, "update_cursor", update);
        if (update) last_audio_sample_cursor_ = next;
        return okResponse(id, "\"audio\":" + payload);
    }
    if (lower == "framebuffer") {
        bool raw = false;
        extractBool(line, "raw", raw);
        return okResponse(id, "\"framebuffer\":" + framebufferJson(raw));
    }
    if (lower == "screen_tiles") return okResponse(id, "\"screen_tiles\":" + screenTilesJson());
    if (lower == "checkpoint_save") {
        std::string name;
        if (!extractString(line, "name", name) || name.empty() || name.size() > 64)
            return errorResponse(id, "bad_checkpoint", "name is required and must be 1..64 characters.");
        bool overwrite = false;
        extractBool(line, "overwrite", overwrite);
        std::map<std::string, EmulatorStateSnapshot>::iterator existing = checkpoints_.find(name);
        if (existing != checkpoints_.end() && !overwrite)
            return errorResponse(id, "checkpoint_exists", "checkpoint already exists; pass overwrite:true to replace it.");
        if (existing == checkpoints_.end() && checkpoints_.size() >= 16)
            return errorResponse(id, "checkpoint_limit", "at most 16 in-memory checkpoints may be retained.");
        checkpoints_[name] = emulator_->captureStateSnapshot();
        std::ostringstream f;
        f << "\"name\":\"" << jsonEscape(name) << "\",\"checkpoint_count\":" << checkpoints_.size()
          << ",\"summary\":" << summaryJson();
        return okResponse(id, f.str());
    }
    if (lower == "checkpoint_load") {
        std::string name;
        if (!extractString(line, "name", name) || name.empty())
            return errorResponse(id, "bad_checkpoint", "name is required.");
        std::map<std::string, EmulatorStateSnapshot>::const_iterator it = checkpoints_.find(name);
        if (it == checkpoints_.end()) return errorResponse(id, "checkpoint_missing", "named checkpoint does not exist.");
        if (!emulator_->restoreStateSnapshot(it->second))
            return errorResponse(id, "checkpoint_restore_failed", "checkpoint could not be restored into the current machine.");
        // Trace history describes the abandoned branch and would otherwise mix
        // events from two different machine timelines. Clear it deliberately.
        emulator_->testing().clearTrace();
        resetBaselines();
        return okResponse(id, "\"name\":\"" + jsonEscape(name) + "\",\"trace_cleared\":true,\"summary\":" + summaryJson());
    }
    if (lower == "checkpoint_list") {
        std::ostringstream f;
        f << "\"checkpoint_count\":" << checkpoints_.size() << ",\"checkpoints\":[";
        bool first = true;
        for (std::map<std::string, EmulatorStateSnapshot>::const_iterator it = checkpoints_.begin(); it != checkpoints_.end(); ++it) {
            if (!first) f << ',';
            first = false;
            f << "{\"name\":\"" << jsonEscape(it->first) << "\",\"frame\":" << it->second.frame_counter
              << ",\"machine_cycle\":" << it->second.machine_cycle
              << ",\"PC\":\"" << hex4(it->second.cpu.regs.pc) << "\"}";
        }
        f << ']';
        return okResponse(id, f.str());
    }
    if (lower == "checkpoint_delete") {
        std::string name;
        if (!extractString(line, "name", name) || name.empty())
            return errorResponse(id, "bad_checkpoint", "name is required.");
        const std::size_t erased = checkpoints_.erase(name);
        if (!erased) return errorResponse(id, "checkpoint_missing", "named checkpoint does not exist.");
        return okResponse(id, "\"name\":\"" + jsonEscape(name) + "\",\"checkpoint_count\":" + std::to_string(checkpoints_.size()));
    }
    if (lower == "checkpoint_clear") {
        const std::size_t cleared = checkpoints_.size();
        checkpoints_.clear();
        return okResponse(id, "\"cleared\":" + std::to_string(cleared) + ",\"checkpoint_count\":0");
    }
    if (lower == "reset") {
        emulator_->reset();
        resetBaselines();
        return okResponse(id, "\"summary\":" + summaryJson());
    }
    if (lower == "power_cycle") {
        emulator_->powerCycle();
        resetBaselines();
        return okResponse(id, "\"summary\":" + summaryJson());
    }
    if (lower == "quit") {
        shouldQuit = true;
        return okResponse(id, "\"bye\":true");
    }

    return errorResponse(id, "unknown_command", "Unknown command '" + cmd + "'. Send describe for the command list.");
}

int AIProtocol::run(std::istream& input, std::ostream& output, std::ostream& errors) {
    if (!emulator_) {
        errors << "AI protocol is not attached to an emulator.\n";
        return 1;
    }
    std::string line;
    while (std::getline(input, line)) {
        if (line.empty()) continue;
        bool quit = false;
        const std::string response = handleLine(line, quit);
        output << response << '\n';
        output.flush();
        if (quit) return 0;
    }
    return 0;
}

} // namespace board_jrpacman
