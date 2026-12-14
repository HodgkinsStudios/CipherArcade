#include "RomSet.h"
#include <algorithm>
#include <cstdio>
#include <dirent.h>
#include <fstream>
#include <sstream>
#include <sys/stat.h>

namespace board_jrpacman {

namespace {
std::string shellQuote(const std::string& s) {
    std::string out("'");
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '\'') out += "'\\''";
        else out += s[i];
    }
    out += "'";
    return out;
}

bool endsWithInsensitive(const std::string& s, const std::string& suffix) {
    if (s.size() < suffix.size()) return false;
    const std::size_t start = s.size() - suffix.size();
    for (std::size_t i = 0; i < suffix.size(); ++i) {
        char a = s[start + i];
        char b = suffix[i];
        if (a >= 'A' && a <= 'Z') a = static_cast<char>(a - 'A' + 'a');
        if (b >= 'A' && b <= 'Z') b = static_cast<char>(b - 'A' + 'a');
        if (a != b) return false;
    }
    return true;
}

std::string baseName(const std::string& p) {
    const std::size_t slash = p.find_last_of("/\\");
    return slash == std::string::npos ? p : p.substr(slash + 1);
}

std::string asciiLower(const std::string& s) {
    std::string out = s;
    for (std::size_t i = 0; i < out.size(); ++i) {
        if (out[i] >= 'A' && out[i] <= 'Z') out[i] = static_cast<char>(out[i] - 'A' + 'a');
    }
    return out;
}
}

RomSet::RomSet() : loaded_(false) {}

void RomSet::clear() {
    loaded_ = false;
    source_path_.clear();
    files_.clear();
}

bool RomSet::load(const std::string& path, std::string& error) {
    clear();
    struct stat st;
    if (stat(path.c_str(), &st) != 0) {
        error = "Path does not exist: " + path;
        return false;
    }

    bool ok = false;
    if (S_ISDIR(st.st_mode)) ok = loadDirectory(path, error);
    else if (endsWithInsensitive(path, ".zip")) ok = loadZipWithUnzip(path, error);
    else {
        error = "Load a Jr. Pac-Man ROM directory or .zip ROM set.";
        return false;
    }

    if (ok) {
        loaded_ = true;
        source_path_ = path;
    }
    return ok;
}

bool RomSet::loadMemory(const std::vector<RomMemoryFile>& files, const std::string& sourceLabel, std::string& error) {
    clear();
    if (files.empty()) {
        error = "Embedded ROM set is empty.";
        return false;
    }
    for (std::size_t i = 0; i < files.size(); ++i) {
        if (!files[i].name || !*files[i].name || (!files[i].data && files[i].size != 0)) {
            error = "Embedded ROM set contains an invalid file entry.";
            clear();
            return false;
        }
        RomFile rf;
        rf.name = baseName(files[i].name);
        rf.data.assign(files[i].data, files[i].data + files[i].size);
        rf.crc32 = crc32(rf.data);
        files_[asciiLower(rf.name)] = rf;
    }
    loaded_ = true;
    source_path_ = sourceLabel;
    error.clear();
    return true;
}

const RomFile* RomSet::find(const std::string& name) const {
    std::map<std::string, RomFile>::const_iterator it = files_.find(asciiLower(name));
    return it == files_.end() ? 0 : &it->second;
}

bool RomSet::hasCanonicalJrPacmanLayout() const {
    return find("jrp8d.8d") && find("jrp8e.8e") && find("jrp8h.8h") &&
           find("jrp8j.8j") && find("jrp8k.8k") && find("jrp2c.2c") &&
           find("jrp2e.2e") && find("a290-27axv-axhd.9p") &&
           find("a290-27axv-bxhd.9e") && find("a290-27axv-cxhd.9f") &&
           find("a290-27axv-dxhd.7p") && find("a290-27axv-exhd.5s");
}

bool RomSet::validateCanonicalJrPacman(std::string& error) const {
    struct Expected { const char* name; std::size_t size; u32 crc; };
    static const Expected expected[] = {
        {"jrp8d.8d", 0x2000, 0xe3fa972eu},
        {"jrp8e.8e", 0x2000, 0xec889e94u},
        {"jrp8h.8h", 0x2000, 0x35f1fc6eu},
        {"jrp8j.8j", 0x2000, 0x9737099eu},
        {"jrp8k.8k", 0x2000, 0x5252dd97u},
        {"jrp2c.2c", 0x2000, 0x0527ff9bu},
        {"jrp2e.2e", 0x2000, 0x73477193u},
        {"a290-27axv-axhd.9p", 0x0100, 0x9f6ea9d8u},
        {"a290-27axv-bxhd.9e", 0x0100, 0x029d35c4u},
        {"a290-27axv-cxhd.9f", 0x0100, 0xeee34a79u},
        {"a290-27axv-dxhd.7p", 0x0100, 0xa9cc86bfu},
        {"a290-27axv-exhd.5s", 0x0100, 0x77245b66u}
    };
    for (std::size_t i = 0; i < sizeof(expected)/sizeof(expected[0]); ++i) {
        const RomFile* f = find(expected[i].name);
        if (!f) {
            error = std::string("Missing canonical Jr. Pac-Man ROM: ") + expected[i].name;
            return false;
        }
        if (f->data.size() != expected[i].size) {
            std::ostringstream o;
            o << expected[i].name << " has size " << f->data.size()
              << ", expected " << expected[i].size << ".";
            error = o.str();
            return false;
        }
        if (f->crc32 != expected[i].crc) {
            std::ostringstream o;
            o << expected[i].name << " CRC32 mismatch (loaded 0x" << std::hex
              << f->crc32 << ", expected 0x" << expected[i].crc << ").";
            error = o.str();
            return false;
        }
    }
    error.clear();
    return true;
}

std::vector<u8> RomSet::assembledProgramROM() const {
    struct Load { const char* name; std::size_t address; };
    static const Load loads[] = {
        {"jrp8d.8d", 0x0000}, {"jrp8e.8e", 0x2000},
        {"jrp8h.8h", 0x8000}, {"jrp8j.8j", 0xA000}, {"jrp8k.8k", 0xC000}
    };
    std::vector<u8> out(0x10000, 0x00);
    for (std::size_t i = 0; i < sizeof(loads)/sizeof(loads[0]); ++i) {
        const RomFile* f = find(loads[i].name);
        if (!f || f->data.size() != 0x2000) return std::vector<u8>();
        std::copy(f->data.begin(), f->data.end(), out.begin() + loads[i].address);
    }

    // Jr. Pac-Man's PAL encryption is address/state dependent.  MAME's
    // pre-decryption table covers exactly the whole 64 KiB CPU address space.
    struct XorRun { unsigned count; u8 value; };
    static const XorRun table[] = {
        {0x00C1,0x00},{0x0002,0x80},{0x0004,0x00},{0x0006,0x80},
        {0x0003,0x00},{0x0002,0x80},{0x0009,0x00},{0x0004,0x80},
        {0x9968,0x00},{0x0001,0x80},{0x0002,0x00},{0x0001,0x80},
        {0x0009,0x00},{0x0002,0x80},{0x0009,0x00},{0x0001,0x80},
        {0x00AF,0x00},{0x000E,0x04},{0x0002,0x00},{0x0004,0x04},
        {0x001E,0x00},{0x0001,0x80},{0x0002,0x00},{0x0001,0x80},
        {0x0002,0x00},{0x0002,0x80},{0x0009,0x00},{0x0002,0x80},
        {0x0009,0x00},{0x0002,0x80},{0x0083,0x00},{0x0001,0x04},
        {0x0001,0x01},{0x0001,0x00},{0x0002,0x05},{0x0001,0x00},
        {0x0003,0x04},{0x0003,0x01},{0x0002,0x00},{0x0001,0x04},
        {0x0003,0x01},{0x0003,0x00},{0x0003,0x04},{0x0001,0x01},
        {0x002E,0x00},{0x0078,0x01},{0x0001,0x04},{0x0001,0x05},
        {0x0001,0x00},{0x0001,0x01},{0x0001,0x04},{0x0002,0x00},
        {0x0001,0x01},{0x0001,0x04},{0x0002,0x00},{0x0001,0x01},
        {0x0001,0x04},{0x0002,0x00},{0x0001,0x01},{0x0001,0x04},
        {0x0001,0x05},{0x0001,0x00},{0x0001,0x01},{0x0001,0x04},
        {0x0002,0x00},{0x0001,0x01},{0x0001,0x04},{0x0002,0x00},
        {0x0001,0x01},{0x0001,0x04},{0x0001,0x05},{0x0001,0x00},
        {0x01B0,0x01},{0x0001,0x00},{0x0002,0x01},{0x00AD,0x00},
        {0x0031,0x01},{0x005C,0x00},{0x0005,0x01},{0x604E,0x00},
        {0,0}
    };
    std::size_t address = 0;
    for (std::size_t i = 0; table[i].count != 0; ++i) {
        for (unsigned j = 0; j < table[i].count; ++j) out[address++] ^= table[i].value;
    }
    if (address != out.size()) return std::vector<u8>();
    return out;
}

std::vector<u8> RomSet::assembledGraphicsROM() const {
    std::vector<u8> out;
    const RomFile* tiles = find("jrp2c.2c");
    const RomFile* sprites = find("jrp2e.2e");
    if (!tiles || !sprites || tiles->data.size() != 0x2000 || sprites->data.size() != 0x2000) return out;
    out.reserve(0x4000);
    out.insert(out.end(), tiles->data.begin(), tiles->data.end());
    out.insert(out.end(), sprites->data.begin(), sprites->data.end());
    return out;
}

std::vector<u8> RomSet::assembledPalettePROM() const {
    const RomFile* lo = find("a290-27axv-bxhd.9e");
    const RomFile* hi = find("a290-27axv-cxhd.9f");
    if (!lo || !hi || lo->data.size() < 32 || hi->data.size() < 32) return std::vector<u8>();
    std::vector<u8> out(32);
    for (std::size_t i = 0; i < out.size(); ++i)
        out[i] = static_cast<u8>((lo->data[i] & 0x0F) | ((hi->data[i] & 0x0F) << 4));
    return out;
}

const RomFile* RomSet::paletteProm() const { return find("a290-27axv-bxhd.9e"); }
const RomFile* RomSet::colorLookupProm() const { return find("a290-27axv-axhd.9p"); }
const RomFile* RomSet::waveformProm() const { return find("a290-27axv-dxhd.7p"); }
const RomFile* RomSet::timingProm() const { return find("a290-27axv-exhd.5s"); }

bool RomSet::loadZipWithUnzip(const std::string& path, std::string& error) {
    const std::string listCmd = "unzip -Z1 " + shellQuote(path) + " 2>/dev/null";
    FILE* pipe = popen(listCmd.c_str(), "r");
    if (!pipe) {
        error = "Unable to run unzip. Install the Ubuntu 'unzip' package.";
        return false;
    }

    std::vector<std::string> names;
    char line[1024];
    while (std::fgets(line, sizeof(line), pipe)) {
        std::string n(line);
        while (!n.empty() && (n[n.size()-1] == '\n' || n[n.size()-1] == '\r')) n.erase(n.size()-1);
        if (!n.empty() && n[n.size()-1] != '/') names.push_back(n);
    }
    const int listRc = pclose(pipe);
    if (listRc != 0 || names.empty()) {
        error = "Could not read ZIP contents (is unzip installed and is the ZIP valid?).";
        return false;
    }

    for (std::size_t i = 0; i < names.size(); ++i) {
        const std::string cmd = "unzip -p " + shellQuote(path) + " " + shellQuote(names[i]) + " 2>/dev/null";
        FILE* fp = popen(cmd.c_str(), "r");
        if (!fp) continue;
        std::vector<u8> data;
        unsigned char buf[4096];
        for (;;) {
            const std::size_t got = std::fread(buf, 1, sizeof(buf), fp);
            if (got) data.insert(data.end(), buf, buf + got);
            if (got < sizeof(buf)) break;
        }
        const int rc = pclose(fp);
        if (rc != 0) continue;

        RomFile rf;
        rf.name = baseName(names[i]);
        rf.data.swap(data);
        rf.crc32 = crc32(rf.data);
        files_[asciiLower(rf.name)] = rf;
    }

    if (files_.empty()) {
        error = "ZIP was readable, but no files could be extracted.";
        return false;
    }
    return true;
}

bool RomSet::loadDirectory(const std::string& path, std::string& error) {
    DIR* d = opendir(path.c_str());
    if (!d) {
        error = "Unable to open ROM directory.";
        return false;
    }
    struct dirent* ent;
    while ((ent = readdir(d)) != 0) {
        if (ent->d_name[0] == '.') continue;
        const std::string full = path + "/" + ent->d_name;
        struct stat st;
        if (stat(full.c_str(), &st) != 0 || !S_ISREG(st.st_mode)) continue;
        std::ifstream in(full.c_str(), std::ios::binary);
        if (!in) continue;
        std::vector<u8> data((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        RomFile rf;
        rf.name = ent->d_name;
        rf.data.swap(data);
        rf.crc32 = crc32(rf.data);
        files_[asciiLower(rf.name)] = rf;
    }
    closedir(d);
    if (files_.empty()) {
        error = "ROM directory contained no readable files.";
        return false;
    }
    return true;
}

u32 RomSet::crc32(const std::vector<u8>& data) {
    u32 crc = 0xFFFFFFFFu;
    for (std::size_t i = 0; i < data.size(); ++i) {
        crc ^= data[i];
        for (int b = 0; b < 8; ++b)
            crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
    }
    return ~crc;
}

} // namespace board_jrpacman
