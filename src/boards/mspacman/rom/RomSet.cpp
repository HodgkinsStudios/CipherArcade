#include "RomSet.h"
#include <algorithm>
#include <cstdio>
#include <dirent.h>
#include <fstream>
#include <sstream>
#include <sys/stat.h>

namespace board_mspacman {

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
        error = "Load a Pac-Man ROM directory or .zip ROM set.";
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

bool RomSet::hasCanonicalMsPacmanLayout() const {
    return find("pacman.6e") && find("pacman.6f") && find("pacman.6h") && find("pacman.6j") &&
           find("u5") && find("u6") && find("u7") &&
           find("5e") && find("5f") && find("82s123.7f") &&
           find("82s126.4a") && find("82s126.1m") && find("82s126.3m");
}

bool RomSet::validateCanonicalMsPacman(std::string& error) const {
    struct Expected { const char* name; std::size_t size; u32 crc; };
    static const Expected expected[] = {
        {"pacman.6e", 0x1000, 0xc1e6ab10u},
        {"pacman.6f", 0x1000, 0x1a6fb2d4u},
        {"pacman.6h", 0x1000, 0xbcdd1bebu},
        {"pacman.6j", 0x1000, 0x817d94e3u},
        {"u5",       0x0800, 0xf45fbbcdu},
        {"u6",       0x1000, 0xa90e7000u},
        {"u7",       0x1000, 0xc82cd714u},
        {"5e",       0x1000, 0x5c281d01u},
        {"5f",       0x1000, 0x615af909u},
        {"82s123.7f", 0x0020, 0x2fc650bdu},
        {"82s126.4a", 0x0100, 0x3eb3a8e4u},
        {"82s126.1m", 0x0100, 0xa9cc86bfu},
        {"82s126.3m", 0x0100, 0x77245b66u}
    };
    for (std::size_t i = 0; i < sizeof(expected)/sizeof(expected[0]); ++i) {
        const RomFile* f = find(expected[i].name);
        if (!f) { error = std::string("Missing canonical Ms. Pac-Man ROM: ") + expected[i].name; return false; }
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

namespace {

inline u8 bitAt(u32 value, int bit) {
    return static_cast<u8>((value >> bit) & 1u);
}

u8 bitswap8(u8 value, int b7, int b6, int b5, int b4, int b3, int b2, int b1, int b0) {
    const int bits[8] = {b7,b6,b5,b4,b3,b2,b1,b0};
    u8 out = 0;
    for (int i = 0; i < 8; ++i) out |= static_cast<u8>(bitAt(value, bits[i]) << (7-i));
    return out;
}

u16 bitswap11(u16 value, int b10, int b9, int b8, int b7, int b6, int b5,
              int b4, int b3, int b2, int b1, int b0) {
    const int bits[11] = {b10,b9,b8,b7,b6,b5,b4,b3,b2,b1,b0};
    u16 out = 0;
    for (int i = 0; i < 11; ++i) out |= static_cast<u16>(((value >> bits[i]) & 1u) << (10-i));
    return out;
}

u16 bitswap12(u16 value, int b11, int b10, int b9, int b8, int b7, int b6,
              int b5, int b4, int b3, int b2, int b1, int b0) {
    const int bits[12] = {b11,b10,b9,b8,b7,b6,b5,b4,b3,b2,b1,b0};
    u16 out = 0;
    for (int i = 0; i < 12; ++i) out |= static_cast<u16>(((value >> bits[i]) & 1u) << (11-i));
    return out;
}

void installMsPacmanPatches(std::vector<u8>& bank) {
    struct Patch { u16 dst; u16 src; };
    static const Patch patches[] = {
        {0x0410,0x8008},{0x08e0,0x81d8},{0x0a30,0x8118},{0x0bd0,0x80d8},
        {0x0c20,0x8120},{0x0e58,0x8168},{0x0ea8,0x8198},{0x1000,0x8020},
        {0x1008,0x8010},{0x1288,0x8098},{0x1348,0x8048},{0x1688,0x8088},
        {0x16b0,0x8188},{0x16d8,0x80c8},{0x16f8,0x81c8},{0x19a8,0x80a8},
        {0x19b8,0x81a8},{0x2060,0x8148},{0x2108,0x8018},{0x21a0,0x81a0},
        {0x2298,0x80a0},{0x23e0,0x80e8},{0x2418,0x8000},{0x2448,0x8058},
        {0x2470,0x8140},{0x2488,0x8080},{0x24b0,0x8180},{0x24d8,0x80c0},
        {0x24f8,0x81c0},{0x2748,0x8050},{0x2780,0x8090},{0x27b8,0x8190},
        {0x2800,0x8028},{0x2b20,0x8100},{0x2b30,0x8110},{0x2bf0,0x81d0},
        {0x2cc0,0x80d0},{0x2cd8,0x80e0},{0x2cf0,0x81e0},{0x2d60,0x8160}
    };
    for (std::size_t p = 0; p < sizeof(patches)/sizeof(patches[0]); ++p)
        for (int i = 0; i < 8; ++i) bank[patches[p].dst + i] = bank[patches[p].src + i];
}

// The original Ms. Pac-Man program has the well-known "blue maze" bug: if a
// credit is inserted during a narrow early-attract-mode window, the first maze
// is initialized with color code 0x01 instead of the normal level-1 0x1d. The
// maze then snaps back after a death or round clear. This project intentionally
// suppresses that original software bug at the user's request. The canonical
// source ROM is still CRC-validated and embedded byte-for-byte; this correction
// is applied only to the assembled execution banks. The established fix changes
// pacman.6e offset/address 0x058b from 0x4a to 0x41.
void applyMsPacmanBlueMazeBugFix(std::vector<u8>& bank) {
    const std::size_t address = 0x058b;
    if (bank.size() > address && bank[address] == 0x4a) bank[address] = 0x41;
}

} // namespace

std::vector<u8> RomSet::assembledProgramROM() const {
    const RomFile* p6e = find("pacman.6e");
    const RomFile* p6f = find("pacman.6f");
    const RomFile* p6h = find("pacman.6h");
    const RomFile* p6j = find("pacman.6j");
    const RomFile* u5 = find("u5");
    const RomFile* u6 = find("u6");
    const RomFile* u7 = find("u7");
    if (!p6e || !p6f || !p6h || !p6j || !u5 || !u6 || !u7) return std::vector<u8>();

    // Raw physical ROM image in the locations used by the daughterboard
    // decryption equations. Empty bus locations are kept 0xff.
    std::vector<u8> raw(0x10000, 0xff);
    std::copy(p6e->data.begin(), p6e->data.end(), raw.begin() + 0x0000);
    std::copy(p6f->data.begin(), p6f->data.end(), raw.begin() + 0x1000);
    std::copy(p6h->data.begin(), p6h->data.end(), raw.begin() + 0x2000);
    std::copy(p6j->data.begin(), p6j->data.end(), raw.begin() + 0x3000);
    std::copy(u5->data.begin(),  u5->data.end(),  raw.begin() + 0x8000);
    std::copy(u6->data.begin(),  u6->data.end(),  raw.begin() + 0x9000);
    std::copy(u7->data.begin(),  u7->data.end(),  raw.begin() + 0xb000);

    std::vector<u8> normal(0x10000, 0xff);
    for (int i = 0; i < 0x4000; ++i) {
        normal[i] = raw[i];
        normal[0x8000 + i] = raw[i];
    }

    std::vector<u8> decoded(0x10000, 0xff);
    for (int i = 0; i < 0x1000; ++i) {
        decoded[0x0000+i] = raw[0x0000+i];
        decoded[0x1000+i] = raw[0x1000+i];
        decoded[0x2000+i] = raw[0x2000+i];
        const u16 a7 = bitswap12(static_cast<u16>(i), 11,3,7,9,10,8,6,5,4,2,1,0);
        decoded[0x3000+i] = bitswap8(raw[0xb000+a7], 0,4,5,7,6,3,2,1);
    }
    for (int i = 0; i < 0x800; ++i) {
        const u16 a5 = bitswap11(static_cast<u16>(i), 8,7,5,9,10,6,3,4,2,1,0);
        const u16 a6 = bitswap11(static_cast<u16>(i), 3,7,9,10,8,6,5,4,2,1,0);
        decoded[0x8000+i] = bitswap8(raw[0x8000+a5], 0,4,5,7,6,3,2,1);
        decoded[0x8800+i] = bitswap8(raw[0x9800+a6], 0,4,5,7,6,3,2,1);
        decoded[0x9000+i] = bitswap8(raw[0x9000+a6], 0,4,5,7,6,3,2,1);
        decoded[0x9800+i] = raw[0x1800+i];
    }
    for (int i = 0; i < 0x1000; ++i) {
        decoded[0xa000+i] = raw[0x2000+i];
        decoded[0xb000+i] = raw[0x3000+i];
    }
    installMsPacmanPatches(decoded);

    // Suppress the original first-maze blue/red palette bug in the decoded
    // daughterboard view only. Keep the physical/normal Pac-Man view byte-exact
    // so the ROM's own startup checksum still sees the canonical data.
    applyMsPacmanBlueMazeBugFix(decoded);

    std::vector<u8> out;
    out.reserve(0x20000);
    out.insert(out.end(), normal.begin(), normal.end());
    out.insert(out.end(), decoded.begin(), decoded.end());
    return out;
}

std::vector<u8> RomSet::assembledGraphicsROM() const {
    std::vector<u8> out;
    const RomFile* a = find("5e");
    const RomFile* b = find("5f");
    if (!a || !b) return out;
    out.insert(out.end(), a->data.begin(), a->data.end());
    out.insert(out.end(), b->data.begin(), b->data.end());
    return out;
}

const RomFile* RomSet::paletteProm() const { return find("82s123.7f"); }
const RomFile* RomSet::colorLookupProm() const { return find("82s126.4a"); }
const RomFile* RomSet::waveformProm() const { return find("82s126.1m"); }
const RomFile* RomSet::timingProm() const { return find("82s126.3m"); }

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

} // namespace board_mspacman
