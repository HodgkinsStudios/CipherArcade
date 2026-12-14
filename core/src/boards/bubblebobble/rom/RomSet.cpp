#include "RomSet.h"
#include <algorithm>
#include <cstdio>
#include <dirent.h>
#include <fstream>
#include <sstream>
#include <sys/stat.h>

namespace board_bubblebobble {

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
        error = "Load a Bubble Bobble ROM directory or .zip ROM set.";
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

bool RomSet::validateCanonicalBubbleBobble(std::string& error) const {
    struct Expected { const char* name; std::size_t size; u32 crc; };
    static const Expected expected[] = {
        {"a71-25.41",0x0100,0x2d0f8545u},{"a78-01.17",0x1000,0xb1bfb53du},
        {"a78-05-1.52",0x10000,0x9f8ee242u},{"a78-06-1.51",0x8000,0x567934b6u},
        {"a78-07.46",0x8000,0x4f9a26e8u},{"a78-08.37",0x8000,0xae11a07bu},
        {"a78-09.12",0x8000,0x20358c22u},{"a78-10.13",0x8000,0x930168a9u},
        {"a78-11.14",0x8000,0x9773e512u},{"a78-12.15",0x8000,0xd045549bu},
        {"a78-13.16",0x8000,0xd0af35c5u},{"a78-14.17",0x8000,0x7b5369a8u},
        {"a78-15.30",0x8000,0x6b61a413u},{"a78-16.31",0x8000,0xb5492d97u},
        {"a78-17.32",0x8000,0xd69762d5u},{"a78-18.33",0x8000,0x9f243b68u},
        {"a78-19.34",0x8000,0x66e9438cu},{"a78-20.35",0x8000,0x9ef863adu}
    };
    for (std::size_t i=0;i<sizeof(expected)/sizeof(expected[0]);++i) {
        const RomFile* f=find(expected[i].name);
        if(!f){ error=std::string("Missing Bubble Bobble ROM: ")+expected[i].name; return false; }
        if(f->data.size()!=expected[i].size){ std::ostringstream o; o<<expected[i].name<<" size mismatch"; error=o.str(); return false; }
        if(f->crc32!=expected[i].crc){ std::ostringstream o; o<<expected[i].name<<" CRC32 mismatch (loaded 0x"<<std::hex<<f->crc32<<", expected 0x"<<expected[i].crc<<")"; error=o.str(); return false; }
    }
    error.clear(); return true;
}

std::vector<u8> RomSet::assembledProgramROM() const {
    std::vector<u8> out(0x30000,0x00);
    const RomFile* fixed=find("a78-06-1.51"); const RomFile* bank=find("a78-05-1.52");
    if(!fixed||!bank) return std::vector<u8>();
    std::copy(fixed->data.begin(),fixed->data.end(),out.begin());
    std::copy(bank->data.begin(),bank->data.end(),out.begin()+0x10000);
    return out;
}

std::vector<u8> RomSet::assembledGraphicsROM() const {
    std::vector<u8> out(0x80000,0x00);
    static const char* names[12]={"a78-09.12","a78-10.13","a78-11.14","a78-12.15","a78-13.16","a78-14.17",
                                  "a78-15.30","a78-16.31","a78-17.32","a78-18.33","a78-19.34","a78-20.35"};
    static const std::size_t offs[12]={0x00000,0x08000,0x10000,0x18000,0x20000,0x28000,
                                       0x40000,0x48000,0x50000,0x58000,0x60000,0x68000};
    for(int i=0;i<12;++i){ const RomFile* f=find(names[i]); if(!f) return std::vector<u8>(); std::copy(f->data.begin(),f->data.end(),out.begin()+offs[i]); }
    for(std::size_t i=0;i<out.size();++i) out[i]^=0xff; // MAME ROMREGION_INVERT
    return out;
}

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

} // namespace board_bubblebobble
