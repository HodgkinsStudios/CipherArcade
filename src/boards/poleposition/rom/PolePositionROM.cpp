#include "../../../runtime_rom.hpp"
#include <algorithm>
#include <iterator>
#define pp3_9_6h_start (::arcade::runtime::begin("systemfiles/rom/pp3_9.6h"))
#define pp3_9_6h_begin (::arcade::runtime::begin("systemfiles/rom/pp3_9.6h"))
#define pp3_9_6h_end (::arcade::runtime::end("systemfiles/rom/pp3_9.6h"))
#define pp1_10b_5h_start (::arcade::runtime::begin("systemfiles/rom/pp1_10b.5h"))
#define pp1_10b_5h_begin (::arcade::runtime::begin("systemfiles/rom/pp1_10b.5h"))
#define pp1_10b_5h_end (::arcade::runtime::end("systemfiles/rom/pp1_10b.5h"))
#define pp3_1_8m_start (::arcade::runtime::begin("systemfiles/rom/pp3_1.8m"))
#define pp3_1_8m_begin (::arcade::runtime::begin("systemfiles/rom/pp3_1.8m"))
#define pp3_1_8m_end (::arcade::runtime::end("systemfiles/rom/pp3_1.8m"))
#define pp3_2_8l_start (::arcade::runtime::begin("systemfiles/rom/pp3_2.8l"))
#define pp3_2_8l_begin (::arcade::runtime::begin("systemfiles/rom/pp3_2.8l"))
#define pp3_2_8l_end (::arcade::runtime::end("systemfiles/rom/pp3_2.8l"))
#define pp3_5_4m_start (::arcade::runtime::begin("systemfiles/rom/pp3_5.4m"))
#define pp3_5_4m_begin (::arcade::runtime::begin("systemfiles/rom/pp3_5.4m"))
#define pp3_5_4m_end (::arcade::runtime::end("systemfiles/rom/pp3_5.4m"))
#define pp3_6_4l_start (::arcade::runtime::begin("systemfiles/rom/pp3_6.4l"))
#define pp3_6_4l_begin (::arcade::runtime::begin("systemfiles/rom/pp3_6.4l"))
#define pp3_6_4l_end (::arcade::runtime::end("systemfiles/rom/pp3_6.4l"))
#define pp3_28_1f_start (::arcade::runtime::begin("systemfiles/rom/pp3_28.1f"))
#define pp3_28_1f_begin (::arcade::runtime::begin("systemfiles/rom/pp3_28.1f"))
#define pp3_28_1f_end (::arcade::runtime::end("systemfiles/rom/pp3_28.1f"))
#define pp1_29_1e_start (::arcade::runtime::begin("systemfiles/rom/pp1_29.1e"))
#define pp1_29_1e_begin (::arcade::runtime::begin("systemfiles/rom/pp1_29.1e"))
#define pp1_29_1e_end (::arcade::runtime::end("systemfiles/rom/pp1_29.1e"))
#define pp3_25_1n_start (::arcade::runtime::begin("systemfiles/rom/pp3_25.1n"))
#define pp3_25_1n_begin (::arcade::runtime::begin("systemfiles/rom/pp3_25.1n"))
#define pp3_25_1n_end (::arcade::runtime::end("systemfiles/rom/pp3_25.1n"))
#define pp3_26_1m_start (::arcade::runtime::begin("systemfiles/rom/pp3_26.1m"))
#define pp3_26_1m_begin (::arcade::runtime::begin("systemfiles/rom/pp3_26.1m"))
#define pp3_26_1m_end (::arcade::runtime::end("systemfiles/rom/pp3_26.1m"))
#define pp1_17_5n_start (::arcade::runtime::begin("systemfiles/rom/pp1_17.5n"))
#define pp1_17_5n_begin (::arcade::runtime::begin("systemfiles/rom/pp1_17.5n"))
#define pp1_17_5n_end (::arcade::runtime::end("systemfiles/rom/pp1_17.5n"))
#define pp1_19_4n_start (::arcade::runtime::begin("systemfiles/rom/pp1_19.4n"))
#define pp1_19_4n_begin (::arcade::runtime::begin("systemfiles/rom/pp1_19.4n"))
#define pp1_19_4n_end (::arcade::runtime::end("systemfiles/rom/pp1_19.4n"))
#define pp1_21_3n_start (::arcade::runtime::begin("systemfiles/rom/pp1_21.3n"))
#define pp1_21_3n_begin (::arcade::runtime::begin("systemfiles/rom/pp1_21.3n"))
#define pp1_21_3n_end (::arcade::runtime::end("systemfiles/rom/pp1_21.3n"))
#define pp1_18_5m_start (::arcade::runtime::begin("systemfiles/rom/pp1_18.5m"))
#define pp1_18_5m_begin (::arcade::runtime::begin("systemfiles/rom/pp1_18.5m"))
#define pp1_18_5m_end (::arcade::runtime::end("systemfiles/rom/pp1_18.5m"))
#define pp1_20_4m_start (::arcade::runtime::begin("systemfiles/rom/pp1_20.4m"))
#define pp1_20_4m_begin (::arcade::runtime::begin("systemfiles/rom/pp1_20.4m"))
#define pp1_20_4m_end (::arcade::runtime::end("systemfiles/rom/pp1_20.4m"))
#define pp1_22_3m_start (::arcade::runtime::begin("systemfiles/rom/pp1_22.3m"))
#define pp1_22_3m_begin (::arcade::runtime::begin("systemfiles/rom/pp1_22.3m"))
#define pp1_22_3m_end (::arcade::runtime::end("systemfiles/rom/pp1_22.3m"))
#define pp1_30_3a_start (::arcade::runtime::begin("systemfiles/rom/pp1_30.3a"))
#define pp1_30_3a_begin (::arcade::runtime::begin("systemfiles/rom/pp1_30.3a"))
#define pp1_30_3a_end (::arcade::runtime::end("systemfiles/rom/pp1_30.3a"))
#define pp1_31_2a_start (::arcade::runtime::begin("systemfiles/rom/pp1_31.2a"))
#define pp1_31_2a_begin (::arcade::runtime::begin("systemfiles/rom/pp1_31.2a"))
#define pp1_31_2a_end (::arcade::runtime::end("systemfiles/rom/pp1_31.2a"))
#define pp1_32_1a_start (::arcade::runtime::begin("systemfiles/rom/pp1_32.1a"))
#define pp1_32_1a_begin (::arcade::runtime::begin("systemfiles/rom/pp1_32.1a"))
#define pp1_32_1a_end (::arcade::runtime::end("systemfiles/rom/pp1_32.1a"))
#define pp1_27_1l_start (::arcade::runtime::begin("systemfiles/rom/pp1_27.1l"))
#define pp1_27_1l_begin (::arcade::runtime::begin("systemfiles/rom/pp1_27.1l"))
#define pp1_27_1l_end (::arcade::runtime::end("systemfiles/rom/pp1_27.1l"))
#define pp1_7_8l_start (::arcade::runtime::begin("systemfiles/rom/pp1-7.8l"))
#define pp1_7_8l_begin (::arcade::runtime::begin("systemfiles/rom/pp1-7.8l"))
#define pp1_7_8l_end (::arcade::runtime::end("systemfiles/rom/pp1-7.8l"))
#define pp1_8_9l_start (::arcade::runtime::begin("systemfiles/rom/pp1-8.9l"))
#define pp1_8_9l_begin (::arcade::runtime::begin("systemfiles/rom/pp1-8.9l"))
#define pp1_8_9l_end (::arcade::runtime::end("systemfiles/rom/pp1-8.9l"))
#define pp1_9_10l_start (::arcade::runtime::begin("systemfiles/rom/pp1-9.10l"))
#define pp1_9_10l_begin (::arcade::runtime::begin("systemfiles/rom/pp1-9.10l"))
#define pp1_9_10l_end (::arcade::runtime::end("systemfiles/rom/pp1-9.10l"))
#define pp2_10_2h_start (::arcade::runtime::begin("systemfiles/rom/pp2-10.2h"))
#define pp2_10_2h_begin (::arcade::runtime::begin("systemfiles/rom/pp2-10.2h"))
#define pp2_10_2h_end (::arcade::runtime::end("systemfiles/rom/pp2-10.2h"))
#define pp1_11_4d_start (::arcade::runtime::begin("systemfiles/rom/pp1-11.4d"))
#define pp1_11_4d_begin (::arcade::runtime::begin("systemfiles/rom/pp1-11.4d"))
#define pp1_11_4d_end (::arcade::runtime::end("systemfiles/rom/pp1-11.4d"))
#define pp1_15_9a_start (::arcade::runtime::begin("systemfiles/rom/pp1-15.9a"))
#define pp1_15_9a_begin (::arcade::runtime::begin("systemfiles/rom/pp1-15.9a"))
#define pp1_15_9a_end (::arcade::runtime::end("systemfiles/rom/pp1-15.9a"))
#define pp1_16_10a_start (::arcade::runtime::begin("systemfiles/rom/pp1-16.10a"))
#define pp1_16_10a_begin (::arcade::runtime::begin("systemfiles/rom/pp1-16.10a"))
#define pp1_16_10a_end (::arcade::runtime::end("systemfiles/rom/pp1-16.10a"))
#define pp1_17_11a_start (::arcade::runtime::begin("systemfiles/rom/pp1-17.11a"))
#define pp1_17_11a_begin (::arcade::runtime::begin("systemfiles/rom/pp1-17.11a"))
#define pp1_17_11a_end (::arcade::runtime::end("systemfiles/rom/pp1-17.11a"))
#define pp1_12_3c_start (::arcade::runtime::begin("systemfiles/rom/pp1-12.3c"))
#define pp1_12_3c_begin (::arcade::runtime::begin("systemfiles/rom/pp1-12.3c"))
#define pp1_12_3c_end (::arcade::runtime::end("systemfiles/rom/pp1-12.3c"))
#define pp3_6_6m_start (::arcade::runtime::begin("systemfiles/rom/pp3-6.6m"))
#define pp3_6_6m_begin (::arcade::runtime::begin("systemfiles/rom/pp3-6.6m"))
#define pp3_6_6m_end (::arcade::runtime::end("systemfiles/rom/pp3-6.6m"))
#define pp1_13_8e_start (::arcade::runtime::begin("systemfiles/rom/pp1-13.8e"))
#define pp1_13_8e_begin (::arcade::runtime::begin("systemfiles/rom/pp1-13.8e"))
#define pp1_13_8e_end (::arcade::runtime::end("systemfiles/rom/pp1-13.8e"))
#define pp1_14_9e_start (::arcade::runtime::begin("systemfiles/rom/pp1-14.9e"))
#define pp1_14_9e_begin (::arcade::runtime::begin("systemfiles/rom/pp1-14.9e"))
#define pp1_14_9e_end (::arcade::runtime::end("systemfiles/rom/pp1-14.9e"))
#define pp1_5_3b_start (::arcade::runtime::begin("systemfiles/rom/pp1-5.3b"))
#define pp1_5_3b_begin (::arcade::runtime::begin("systemfiles/rom/pp1-5.3b"))
#define pp1_5_3b_end (::arcade::runtime::end("systemfiles/rom/pp1-5.3b"))
#define pp1_15_6a_start (::arcade::runtime::begin("systemfiles/rom/pp1_15.6a"))
#define pp1_15_6a_begin (::arcade::runtime::begin("systemfiles/rom/pp1_15.6a"))
#define pp1_15_6a_end (::arcade::runtime::end("systemfiles/rom/pp1_15.6a"))
#define pp1_16_5a_start (::arcade::runtime::begin("systemfiles/rom/pp1_16.5a"))
#define pp1_16_5a_begin (::arcade::runtime::begin("systemfiles/rom/pp1_16.5a"))
#define pp1_16_5a_end (::arcade::runtime::end("systemfiles/rom/pp1_16.5a"))
#define pp2_11_2e_start (::arcade::runtime::begin("systemfiles/rom/pp2_11.2e"))
#define pp2_11_2e_begin (::arcade::runtime::begin("systemfiles/rom/pp2_11.2e"))
#define pp2_11_2e_end (::arcade::runtime::end("systemfiles/rom/pp2_11.2e"))
#define pp2_12_2f_start (::arcade::runtime::begin("systemfiles/rom/pp2_12.2f"))
#define pp2_12_2f_begin (::arcade::runtime::begin("systemfiles/rom/pp2_12.2f"))
#define pp2_12_2f_end (::arcade::runtime::end("systemfiles/rom/pp2_12.2f"))
#define pp2_13_1e_start (::arcade::runtime::begin("systemfiles/rom/pp2_13.1e"))
#define pp2_13_1e_begin (::arcade::runtime::begin("systemfiles/rom/pp2_13.1e"))
#define pp2_13_1e_end (::arcade::runtime::end("systemfiles/rom/pp2_13.1e"))
#define pp1_4_9h_start (::arcade::runtime::begin("systemfiles/rom/pp1-4.9h"))
#define pp1_4_9h_begin (::arcade::runtime::begin("systemfiles/rom/pp1-4.9h"))
#define pp1_4_9h_end (::arcade::runtime::end("systemfiles/rom/pp1-4.9h"))
#define namco51_mcu_start (::arcade::runtime::begin("systemfiles/bios/51xx.bin"))
#define namco51_mcu_begin (::arcade::runtime::begin("systemfiles/bios/51xx.bin"))
#define namco51_mcu_end (::arcade::runtime::end("systemfiles/bios/51xx.bin"))
#define namco52_mcu_start (::arcade::runtime::begin("systemfiles/bios/52xx.bin"))
#define namco52_mcu_begin (::arcade::runtime::begin("systemfiles/bios/52xx.bin"))
#define namco52_mcu_end (::arcade::runtime::end("systemfiles/bios/52xx.bin"))
#define namco53_mcu_start (::arcade::runtime::begin("systemfiles/bios/53xx.bin"))
#define namco53_mcu_begin (::arcade::runtime::begin("systemfiles/bios/53xx.bin"))
#define namco53_mcu_end (::arcade::runtime::end("systemfiles/bios/53xx.bin"))
#define namco54_mcu_start (::arcade::runtime::begin("systemfiles/bios/54xx.bin"))
#define namco54_mcu_begin (::arcade::runtime::begin("systemfiles/bios/54xx.bin"))
#define namco54_mcu_end (::arcade::runtime::end("systemfiles/bios/54xx.bin"))
#include "PolePositionROM.h"
#include <algorithm>
#include <cstring>
















































namespace board_poleposition {
PolePositionROM::PolePositionROM() {
 maincpu.fill(0xff); sub1.fill(0); sub2.fill(0); chars.fill(0); tiles.fill(0); sprites.fill(0); bigsprites.fill(0); road.fill(0); scalelut.fill(0); proms.fill(0); namco.fill(0); engine.fill(0); voice52.fill(0xff); sync.fill(0); mcu51.fill(0); mcu52.fill(0); mcu53.fill(0); mcu54.fill(0);
}

namespace { template<std::size_t N> void cp(std::array<u8,N>& d, std::size_t off, const unsigned char* s, std::size_t n){ std::copy(s,s+n,d.begin()+off); } }

bool loadEmbeddedPolePositionROM(PolePositionROM& r, std::string& error) {
 r = PolePositionROM();
 cp(r.maincpu,0x0000,pp3_9_6h_start,0x2000); cp(r.maincpu,0x2000,pp1_10b_5h_start,0x1000);
 for (std::size_t i=0;i<0x2000;i++){ r.sub1[i*2]=pp3_2_8l_start[i]; r.sub1[i*2+1]=pp3_1_8m_start[i]; r.sub2[i*2]=pp3_6_4l_start[i]; r.sub2[i*2+1]=pp3_5_4m_start[i]; }
 cp(r.chars,0,pp3_28_1f_start,0x1000); cp(r.tiles,0,pp1_29_1e_start,0x1000); cp(r.sprites,0,pp3_25_1n_start,0x2000); cp(r.sprites,0x2000,pp3_26_1m_start,0x2000);
 cp(r.bigsprites,0x0000,pp1_17_5n_start,0x2000); cp(r.bigsprites,0x2000,pp1_19_4n_start,0x2000); cp(r.bigsprites,0x4000,pp1_21_3n_start,0x2000); cp(r.bigsprites,0x8000,pp1_18_5m_start,0x2000); cp(r.bigsprites,0xa000,pp1_20_4m_start,0x2000); cp(r.bigsprites,0xc000,pp1_22_3m_start,0x2000);
 cp(r.road,0,pp1_30_3a_start,0x2000); cp(r.road,0x2000,pp1_31_2a_start,0x2000); cp(r.road,0x4000,pp1_32_1a_start,0x1000); cp(r.scalelut,0,pp1_27_1l_start,0x1000);
 cp(r.proms,0x000,pp1_7_8l_start,0x100); cp(r.proms,0x100,pp1_8_9l_start,0x100); cp(r.proms,0x200,pp1_9_10l_start,0x100); cp(r.proms,0x300,pp2_10_2h_start,0x100); cp(r.proms,0x400,pp1_11_4d_start,0x100); cp(r.proms,0x500,pp1_15_9a_start,0x100); cp(r.proms,0x600,pp1_16_10a_start,0x100); cp(r.proms,0x700,pp1_17_11a_start,0x100); cp(r.proms,0x800,pp1_12_3c_start,0x400); cp(r.proms,0xc00,pp3_6_6m_start,0x400); cp(r.proms,0x1000,pp1_13_8e_start,0x20); cp(r.proms,0x1020,pp1_14_9e_start,0x20);
 cp(r.namco,0,pp1_5_3b_start,0x100); cp(r.engine,0,pp1_15_6a_start,0x2000); cp(r.engine,0x2000,pp1_16_5a_start,0x2000); cp(r.voice52,0,pp2_11_2e_start,0x2000); cp(r.voice52,0x2000,pp2_12_2f_start,0x2000); cp(r.voice52,0x4000,pp2_13_1e_start,0x2000); cp(r.sync,0,pp1_4_9h_start,0x100); cp(r.mcu51,0,namco51_mcu_start,0x400); cp(r.mcu52,0,namco52_mcu_start,0x400); cp(r.mcu53,0,namco53_mcu_start,0x400); cp(r.mcu54,0,namco54_mcu_start,0x400);
 error.clear(); return true;
}
} // namespace board_poleposition
