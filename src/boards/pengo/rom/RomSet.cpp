#include "RomSet.h"
#include <algorithm>
#include <cstdio>
#include <dirent.h>
#include <fstream>
#include <sstream>
#include <sys/stat.h>

namespace board_pengo {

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
        error = "Load a Pengo ROM directory or .zip ROM set.";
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

bool RomSet::hasCanonicalPengoLayout() const {
    static const char* names[] = {
        "ep1689c.8", "ep1690b.7", "ep1691b.15", "ep1692b.14",
        "ep1693b.21", "ep1694b.20", "ep5118b.32", "ep5119c.31",
        "ep1640.92", "ep1695.105", "pr1633.78", "pr1634.88",
        "pr1635.51", "pr1636.70"
    };
    for (std::size_t i = 0; i < sizeof(names)/sizeof(names[0]); ++i)
        if (!find(names[i])) return false;
    return true;
}

bool RomSet::validateCanonicalPengo(std::string& error) const {
    struct Expected { const char* name; std::size_t size; u32 crc; };
    static const Expected expected[] = {
        {"ep1689c.8",   0x1000, 0xf37066a8u},
        {"ep1690b.7",   0x1000, 0xbaf48143u},
        {"ep1691b.15",  0x1000, 0xadf0eba0u},
        {"ep1692b.14",  0x1000, 0xa086d60fu},
        {"ep1693b.21",  0x1000, 0xb72084ecu},
        {"ep1694b.20",  0x1000, 0x94194a89u},
        {"ep5118b.32",  0x1000, 0xaf7b12c4u},
        {"ep5119c.31",  0x1000, 0x933950feu},
        {"ep1640.92",   0x2000, 0xd7eec6cdu},
        {"ep1695.105",  0x2000, 0x5bfd26e9u},
        {"pr1633.78",   0x0020, 0x3a5844ecu},
        {"pr1634.88",   0x0400, 0x766b139bu},
        {"pr1635.51",   0x0100, 0xc29dea27u},
        {"pr1636.70",   0x0100, 0x77245b66u}
    };
    for (std::size_t i = 0; i < sizeof(expected)/sizeof(expected[0]); ++i) {
        const RomFile* f = find(expected[i].name);
        if (!f) { error = std::string("Missing required Pengo ROM: ") + expected[i].name; return false; }
        if (f->data.size() != expected[i].size) {
            std::ostringstream o; o << expected[i].name << " has size " << f->data.size()
                                   << ", expected " << expected[i].size << ".";
            error = o.str(); return false;
        }
        if (f->crc32 != expected[i].crc) {
            std::ostringstream o; o << expected[i].name << " CRC32 mismatch (loaded 0x" << std::hex
                                   << f->crc32 << ", expected 0x" << expected[i].crc << ").";
            error = o.str(); return false;
        }
    }
    error.clear();
    return true;
}

std::vector<u8> RomSet::assembledProgramROM() const {
    static const char* names[] = {
        "ep1689c.8", "ep1690b.7", "ep1691b.15", "ep1692b.14",
        "ep1693b.21", "ep1694b.20", "ep5118b.32", "ep5119c.31"
    };
    std::vector<u8> out;
    out.reserve(0x8000);
    for (int i = 0; i < 8; ++i) {
        const RomFile* f = find(names[i]);
        if (!f || f->data.size() != 0x1000) return std::vector<u8>();
        out.insert(out.end(), f->data.begin(), f->data.end());
    }
    return out;
}

std::vector<u8> RomSet::assembledGraphicsROM() const {
    const RomFile* a = find("ep1640.92");
    const RomFile* b = find("ep1695.105");
    if (!a || !b || a->data.size() != 0x2000 || b->data.size() != 0x2000)
        return std::vector<u8>();
    std::vector<u8> out(0x4000);
    std::copy(a->data.begin(), a->data.begin() + 0x1000, out.begin() + 0x0000);
    std::copy(b->data.begin(), b->data.begin() + 0x1000, out.begin() + 0x1000);
    std::copy(a->data.begin() + 0x1000, a->data.end(), out.begin() + 0x2000);
    std::copy(b->data.begin() + 0x1000, b->data.end(), out.begin() + 0x3000);
    return out;
}

const RomFile* RomSet::paletteProm() const { return find("pr1633.78"); }
const RomFile* RomSet::colorLookupProm() const { return find("pr1634.88"); }
const RomFile* RomSet::waveformProm() const { return find("pr1635.51"); }
const RomFile* RomSet::timingProm() const { return find("pr1636.70"); }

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

} // namespace board_pengo
