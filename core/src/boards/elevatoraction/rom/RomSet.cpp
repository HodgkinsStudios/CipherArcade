#include "RomSet.h"
#include <algorithm>
#include <iomanip>
#include <sstream>

namespace board_elevatoraction {

RomSet::RomSet() : loaded_(false) {}

std::string RomSet::lower(const std::string& s) {
    std::string r = s;
    for (std::size_t i = 0; i < r.size(); ++i)
        if (r[i] >= 'A' && r[i] <= 'Z') r[i] = static_cast<char>(r[i] - 'A' + 'a');
    return r;
}

void RomSet::clear() {
    loaded_ = false;
    source_path_.clear();
    files_.clear();
}

bool RomSet::loadMemory(const std::vector<RomMemoryFile>& files, const std::string& sourceLabel, std::string& error) {
    clear();
    if (files.empty()) { error = "Embedded Elevator Action ROM set is empty."; return false; }
    for (std::size_t i = 0; i < files.size(); ++i) {
        if (!files[i].name || !*files[i].name || (!files[i].data && files[i].size)) {
            error = "Embedded ROM table contains an invalid entry.";
            clear();
            return false;
        }
        RomFile f;
        f.name = files[i].name;
        f.data.assign(files[i].data, files[i].data + files[i].size);
        f.crc32 = crc32(f.data);
        files_[lower(f.name)] = f;
    }
    loaded_ = true;
    source_path_ = sourceLabel;
    error.clear();
    return true;
}

const RomFile* RomSet::find(const std::string& name) const {
    std::map<std::string, RomFile>::const_iterator it = files_.find(lower(name));
    return it == files_.end() ? 0 : &it->second;
}

bool RomSet::validateElevatorAction(std::string& error) const {
    struct Expected { const char* name; std::size_t size; u32 crc; };
    static const Expected expected[] = {
        {"ea-ic69.bin",0x1000,0x24e277efu},{"ea-ic68.bin",0x1000,0x13702e39u},
        {"ea-ic67.bin",0x1000,0x46f52646u},{"ea-ic66.bin",0x1000,0xe22fe57eu},
        {"ea-ic65.bin",0x1000,0xc10691d7u},{"ea-ic64.bin",0x1000,0x8913b293u},
        {"ea-ic55.bin",0x1000,0x1cabda08u},{"ea-ic54.bin",0x1000,0xf4647b4fu},
        {"ea-ic70.bin",0x1000,0x6d5f57cbu},{"ea-ic71.bin",0x1000,0xf0a769a1u},
        {"ba3.11",     0x0800,0x9ce75afcu},
        {"ea-ic1.bin", 0x1000,0xbbbb3fbau},{"ea-ic2.bin",0x1000,0x639cc2fdu},
        {"ea-ic3.bin", 0x1000,0x61317eeau},{"ea-ic4.bin",0x1000,0x55446482u},
        {"ea-ic5.bin", 0x1000,0x77895c0fu},{"ea-ic6.bin",0x1000,0x9a1b6901u},
        {"ea-ic7.bin", 0x1000,0x839112ecu},{"ea-ic8.bin",0x1000,0xdb7ff692u},
        {"eb16.22",    0x0100,0xb833b5eau}
    };
    for (std::size_t i = 0; i < sizeof(expected)/sizeof(expected[0]); ++i) {
        const RomFile* f = find(expected[i].name);
        if (!f) { error = std::string("Missing Elevator Action ROM: ") + expected[i].name; return false; }
        if (f->data.size() != expected[i].size) {
            std::ostringstream ss; ss << expected[i].name << " has " << f->data.size()
                                      << " bytes; expected " << expected[i].size << '.';
            error = ss.str(); return false;
        }
        if (f->crc32 != expected[i].crc) {
            std::ostringstream ss; ss << expected[i].name << " CRC32 mismatch (loaded 0x"
                                      << std::hex << std::setfill('0') << std::setw(8) << f->crc32
                                      << ", expected 0x" << std::setw(8) << expected[i].crc << ").";
            error = ss.str(); return false;
        }
    }
    error.clear();
    return true;
}

static bool appendFile(const RomSet& set, std::vector<u8>& out, std::size_t offset, const char* name) {
    const RomFile* f = set.find(name);
    if (!f || offset + f->data.size() > out.size()) return false;
    std::copy(f->data.begin(), f->data.end(), out.begin() + static_cast<std::ptrdiff_t>(offset));
    return true;
}

std::vector<u8> RomSet::assembledMainROM() const {
    std::vector<u8> out(0x12000, 0xff);
    static const char* names[] = {"ea-ic69.bin","ea-ic68.bin","ea-ic67.bin","ea-ic66.bin",
                                  "ea-ic65.bin","ea-ic64.bin","ea-ic55.bin","ea-ic54.bin"};
    for (int i = 0; i < 8; ++i) if (!appendFile(*this, out, static_cast<std::size_t>(i)*0x1000, names[i])) return std::vector<u8>();
    return out;
}

std::vector<u8> RomSet::assembledAudioROM() const {
    std::vector<u8> out(0x10000, 0xff);
    if (!appendFile(*this,out,0x0000,"ea-ic70.bin") || !appendFile(*this,out,0x1000,"ea-ic71.bin")) return std::vector<u8>();
    return out;
}

std::vector<u8> RomSet::assembledGraphicsROM() const {
    std::vector<u8> out(0x8000, 0xff);
    static const char* names[] = {"ea-ic1.bin","ea-ic2.bin","ea-ic3.bin","ea-ic4.bin",
                                  "ea-ic5.bin","ea-ic6.bin","ea-ic7.bin","ea-ic8.bin"};
    for (int i = 0; i < 8; ++i) if (!appendFile(*this,out,static_cast<std::size_t>(i)*0x1000,names[i])) return std::vector<u8>();
    return out;
}

std::vector<u8> RomSet::mcuROM() const { const RomFile* f=find("ba3.11"); return f ? f->data : std::vector<u8>(); }
std::vector<u8> RomSet::priorityPROM() const { const RomFile* f=find("eb16.22"); return f ? f->data : std::vector<u8>(); }

u32 RomSet::crc32(const std::vector<u8>& data) {
    u32 crc = 0xffffffffu;
    for (std::size_t i=0;i<data.size();++i) {
        crc ^= data[i];
        for (int b=0;b<8;++b) crc=(crc>>1) ^ (0xedb88320u & (0u-(crc&1u)));
    }
    return ~crc;
}

} // namespace board_elevatoraction
