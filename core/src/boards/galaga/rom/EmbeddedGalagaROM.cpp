#include "../../../runtime_rom.hpp"
#include <algorithm>
#include <iterator>
#define gal_1b_start (::arcade::runtime::begin("systemfiles/rom/gg1_1b.3p"))
#define gal_1b_begin (::arcade::runtime::begin("systemfiles/rom/gg1_1b.3p"))
#define gal_1b_end (::arcade::runtime::end("systemfiles/rom/gg1_1b.3p"))
#define gal_2b_start (::arcade::runtime::begin("systemfiles/rom/gg1_2b.3m"))
#define gal_2b_begin (::arcade::runtime::begin("systemfiles/rom/gg1_2b.3m"))
#define gal_2b_end (::arcade::runtime::end("systemfiles/rom/gg1_2b.3m"))
#define gal_3_start (::arcade::runtime::begin("systemfiles/rom/gg1_3.2m"))
#define gal_3_begin (::arcade::runtime::begin("systemfiles/rom/gg1_3.2m"))
#define gal_3_end (::arcade::runtime::end("systemfiles/rom/gg1_3.2m"))
#define gal_4b_start (::arcade::runtime::begin("systemfiles/rom/gg1_4b.2l"))
#define gal_4b_begin (::arcade::runtime::begin("systemfiles/rom/gg1_4b.2l"))
#define gal_4b_end (::arcade::runtime::end("systemfiles/rom/gg1_4b.2l"))
#define gal_5b_start (::arcade::runtime::begin("systemfiles/rom/gg1_5b.3f"))
#define gal_5b_begin (::arcade::runtime::begin("systemfiles/rom/gg1_5b.3f"))
#define gal_5b_end (::arcade::runtime::end("systemfiles/rom/gg1_5b.3f"))
#define gal_7b_start (::arcade::runtime::begin("systemfiles/rom/gg1_7b.2c"))
#define gal_7b_begin (::arcade::runtime::begin("systemfiles/rom/gg1_7b.2c"))
#define gal_7b_end (::arcade::runtime::end("systemfiles/rom/gg1_7b.2c"))
#define gal_9_start (::arcade::runtime::begin("systemfiles/rom/gg1_9.4l"))
#define gal_9_begin (::arcade::runtime::begin("systemfiles/rom/gg1_9.4l"))
#define gal_9_end (::arcade::runtime::end("systemfiles/rom/gg1_9.4l"))
#define gal_11_start (::arcade::runtime::begin("systemfiles/rom/gg1_11.4d"))
#define gal_11_begin (::arcade::runtime::begin("systemfiles/rom/gg1_11.4d"))
#define gal_11_end (::arcade::runtime::end("systemfiles/rom/gg1_11.4d"))
#define gal_10_start (::arcade::runtime::begin("systemfiles/rom/gg1_10.4f"))
#define gal_10_begin (::arcade::runtime::begin("systemfiles/rom/gg1_10.4f"))
#define gal_10_end (::arcade::runtime::end("systemfiles/rom/gg1_10.4f"))
#define gal_p5_start (::arcade::runtime::begin("systemfiles/rom/prom-5.5n"))
#define gal_p5_begin (::arcade::runtime::begin("systemfiles/rom/prom-5.5n"))
#define gal_p5_end (::arcade::runtime::end("systemfiles/rom/prom-5.5n"))
#define gal_p4_start (::arcade::runtime::begin("systemfiles/rom/prom-4.2n"))
#define gal_p4_begin (::arcade::runtime::begin("systemfiles/rom/prom-4.2n"))
#define gal_p4_end (::arcade::runtime::end("systemfiles/rom/prom-4.2n"))
#define gal_p3_start (::arcade::runtime::begin("systemfiles/rom/prom-3.1c"))
#define gal_p3_begin (::arcade::runtime::begin("systemfiles/rom/prom-3.1c"))
#define gal_p3_end (::arcade::runtime::end("systemfiles/rom/prom-3.1c"))
#define gal_p1_start (::arcade::runtime::begin("systemfiles/rom/prom-1.1d"))
#define gal_p1_begin (::arcade::runtime::begin("systemfiles/rom/prom-1.1d"))
#define gal_p1_end (::arcade::runtime::end("systemfiles/rom/prom-1.1d"))
#define gal_p2_start (::arcade::runtime::begin("systemfiles/rom/prom-2.5c"))
#define gal_p2_begin (::arcade::runtime::begin("systemfiles/rom/prom-2.5c"))
#define gal_p2_end (::arcade::runtime::end("systemfiles/rom/prom-2.5c"))
#define gal_51xx_start (::arcade::runtime::begin("systemfiles/extra/51xx.bin"))
#define gal_51xx_begin (::arcade::runtime::begin("systemfiles/extra/51xx.bin"))
#define gal_51xx_end (::arcade::runtime::end("systemfiles/extra/51xx.bin"))
#define gal_54xx_start (::arcade::runtime::begin("systemfiles/extra/54xx.bin"))
#define gal_54xx_begin (::arcade::runtime::begin("systemfiles/extra/54xx.bin"))
#define gal_54xx_end (::arcade::runtime::end("systemfiles/extra/54xx.bin"))
#include "EmbeddedGalagaROM.h"
#include <cstring>
namespace board_galaga {
namespace {


















bool copyExact(std::vector<u8>& dst, const unsigned char* a, const unsigned char* b, std::size_t n, const char* name, std::string& error) {
    const std::size_t got = static_cast<std::size_t>(b-a);
    if (got != n) { error = std::string("Embedded ROM size mismatch for ") + name; return false; }
    dst.assign(a,b); return true;
}
bool copyBlock(u8* dst, const unsigned char* a, const unsigned char* b, std::size_t n, const char* name, std::string& error) {
    const std::size_t got = static_cast<std::size_t>(b-a);
    if (got != n) { error = std::string("Embedded ROM size mismatch for ") + name; return false; }
    std::memcpy(dst,a,n); return true;
}
}
bool loadEmbeddedGalagaROM(GalagaRomImage& out, std::string& error) {
    out = GalagaRomImage();
    if (!copyBlock(&out.main[0x0000],gal_1b_start,gal_1b_end,0x1000,"gg1_1b.3p",error)) return false;
    if (!copyBlock(&out.main[0x1000],gal_2b_start,gal_2b_end,0x1000,"gg1_2b.3m",error)) return false;
    if (!copyBlock(&out.main[0x2000],gal_3_start, gal_3_end, 0x1000,"gg1_3.2m",error)) return false;
    if (!copyBlock(&out.main[0x3000],gal_4b_start,gal_4b_end,0x1000,"gg1_4b.2l",error)) return false;
    if (!copyBlock(&out.sub[0x0000], gal_5b_start,gal_5b_end,0x1000,"gg1_5b.3f",error)) return false;
    if (!copyBlock(&out.sound[0x0000],gal_7b_start,gal_7b_end,0x1000,"gg1_7b.2c",error)) return false;
    if (!copyExact(out.chars,gal_9_start,gal_9_end,0x1000,"gg1_9.4l",error)) return false;
    std::vector<u8> s1,s2;
    if (!copyExact(s1,gal_11_start,gal_11_end,0x1000,"gg1_11.4d",error)) return false;
    if (!copyExact(s2,gal_10_start,gal_10_end,0x1000,"gg1_10.4f",error)) return false;
    out.sprites=s1; out.sprites.insert(out.sprites.end(),s2.begin(),s2.end());
    if (!copyExact(out.palette,gal_p5_start,gal_p5_end,0x20,"prom-5.5n",error)) return false;
    if (!copyExact(out.charLookup,gal_p4_start,gal_p4_end,0x100,"prom-4.2n",error)) return false;
    if (!copyExact(out.spriteLookup,gal_p3_start,gal_p3_end,0x100,"prom-3.1c",error)) return false;
    if (!copyExact(out.waveform,gal_p1_start,gal_p1_end,0x100,"prom-1.1d",error)) return false;
    if (!copyExact(out.timing,gal_p2_start,gal_p2_end,0x100,"prom-2.5c",error)) return false;
    if (!copyBlock(out.mcu51.data(),gal_51xx_start,gal_51xx_end,0x400,"51xx.bin",error)) return false;
    if (!copyBlock(out.mcu54.data(),gal_54xx_start,gal_54xx_end,0x400,"54xx.bin",error)) return false;
    error.clear(); return true;
}
}
