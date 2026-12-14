#include "../../../runtime_rom.hpp"
#include <algorithm>
#include <iterator>
#define profrom_0_start (::arcade::runtime::begin("rom/pps1"))
#define profrom_0_begin (::arcade::runtime::begin("rom/pps1"))
#define profrom_0_end (::arcade::runtime::end("rom/pps1"))
#define profrom_1_start (::arcade::runtime::begin("rom/pps2"))
#define profrom_1_begin (::arcade::runtime::begin("rom/pps2"))
#define profrom_1_end (::arcade::runtime::end("rom/pps2"))
#define profrom_2_start (::arcade::runtime::begin("rom/pps3"))
#define profrom_2_begin (::arcade::runtime::begin("rom/pps3"))
#define profrom_2_end (::arcade::runtime::end("rom/pps3"))
#define profrom_3_start (::arcade::runtime::begin("rom/pps4"))
#define profrom_3_begin (::arcade::runtime::begin("rom/pps4"))
#define profrom_3_end (::arcade::runtime::end("rom/pps4"))
#define profrom_4_start (::arcade::runtime::begin("rom/pps5"))
#define profrom_4_begin (::arcade::runtime::begin("rom/pps5"))
#define profrom_4_end (::arcade::runtime::end("rom/pps5"))
#define profrom_5_start (::arcade::runtime::begin("rom/pps6"))
#define profrom_5_begin (::arcade::runtime::begin("rom/pps6"))
#define profrom_5_end (::arcade::runtime::end("rom/pps6"))
#define profrom_6_start (::arcade::runtime::begin("rom/pps7"))
#define profrom_6_begin (::arcade::runtime::begin("rom/pps7"))
#define profrom_6_end (::arcade::runtime::end("rom/pps7"))
#define profrom_7_start (::arcade::runtime::begin("rom/pps8"))
#define profrom_7_begin (::arcade::runtime::begin("rom/pps8"))
#define profrom_7_end (::arcade::runtime::end("rom/pps8"))
#define profrom_8_start (::arcade::runtime::begin("rom/pps9"))
#define profrom_8_begin (::arcade::runtime::begin("rom/pps9"))
#define profrom_8_end (::arcade::runtime::end("rom/pps9"))
#define profrom_9_start (::arcade::runtime::begin("rom/ppq1"))
#define profrom_9_begin (::arcade::runtime::begin("rom/ppq1"))
#define profrom_9_end (::arcade::runtime::end("rom/ppq1"))
#define profrom_10_start (::arcade::runtime::begin("rom/ppq2"))
#define profrom_10_begin (::arcade::runtime::begin("rom/ppq2"))
#define profrom_10_end (::arcade::runtime::end("rom/ppq2"))
#define profrom_11_start (::arcade::runtime::begin("rom/ppq3"))
#define profrom_11_begin (::arcade::runtime::begin("rom/ppq3"))
#define profrom_11_end (::arcade::runtime::end("rom/ppq3"))
#define profrom_12_start (::arcade::runtime::begin("rom/ppq4"))
#define profrom_12_begin (::arcade::runtime::begin("rom/ppq4"))
#define profrom_12_end (::arcade::runtime::end("rom/ppq4"))
#define profrom_13_start (::arcade::runtime::begin("rom/ppq5"))
#define profrom_13_begin (::arcade::runtime::begin("rom/ppq5"))
#define profrom_13_end (::arcade::runtime::end("rom/ppq5"))
#define profrom_14_start (::arcade::runtime::begin("rom/ppq6"))
#define profrom_14_begin (::arcade::runtime::begin("rom/ppq6"))
#define profrom_14_end (::arcade::runtime::end("rom/ppq6"))
#define profrom_15_start (::arcade::runtime::begin("rom/ppq7"))
#define profrom_15_begin (::arcade::runtime::begin("rom/ppq7"))
#define profrom_15_end (::arcade::runtime::end("rom/ppq7"))
#define profrom_16_start (::arcade::runtime::begin("rom/ppq8"))
#define profrom_16_begin (::arcade::runtime::begin("rom/ppq8"))
#define profrom_16_end (::arcade::runtime::end("rom/ppq8"))
#define profrom_17_start (::arcade::runtime::begin("rom/ppq9"))
#define profrom_17_begin (::arcade::runtime::begin("rom/ppq9"))
#define profrom_17_end (::arcade::runtime::end("rom/ppq9"))
#define profrom_18_start (::arcade::runtime::begin("rom/ppq10"))
#define profrom_18_begin (::arcade::runtime::begin("rom/ppq10"))
#define profrom_18_end (::arcade::runtime::end("rom/ppq10"))
#define profrom_19_start (::arcade::runtime::begin("rom/ppq11"))
#define profrom_19_begin (::arcade::runtime::begin("rom/ppq11"))
#define profrom_19_end (::arcade::runtime::end("rom/ppq11"))
#define profrom_20_start (::arcade::runtime::begin("rom/ppq12"))
#define profrom_20_begin (::arcade::runtime::begin("rom/ppq12"))
#define profrom_20_end (::arcade::runtime::end("rom/ppq12"))
#define profrom_21_start (::arcade::runtime::begin("rom/ppq13"))
#define profrom_21_begin (::arcade::runtime::begin("rom/ppq13"))
#define profrom_21_end (::arcade::runtime::end("rom/ppq13"))
#define profrom_22_start (::arcade::runtime::begin("rom/ppq14"))
#define profrom_22_begin (::arcade::runtime::begin("rom/ppq14"))
#define profrom_22_end (::arcade::runtime::end("rom/ppq14"))
#define profrom_23_start (::arcade::runtime::begin("rom/pls153a_cpu.u12"))
#define profrom_23_begin (::arcade::runtime::begin("rom/pls153a_cpu.u12"))
#define profrom_23_end (::arcade::runtime::end("rom/pls153a_cpu.u12"))
#define profrom_24_start (::arcade::runtime::begin("rom/pls153a_cpu.u16"))
#define profrom_24_begin (::arcade::runtime::begin("rom/pls153a_cpu.u16"))
#define profrom_24_end (::arcade::runtime::end("rom/pls153a_cpu.u16"))
#define profrom_25_start (::arcade::runtime::begin("rom/pls153a_epr.u6"))
#define profrom_25_begin (::arcade::runtime::begin("rom/pls153a_epr.u6"))
#define profrom_25_end (::arcade::runtime::end("rom/pls153a_epr.u6"))
#define profrom_26_start (::arcade::runtime::begin("rom/pls153a_epr.u7"))
#define profrom_26_begin (::arcade::runtime::begin("rom/pls153a_epr.u7"))
#define profrom_26_end (::arcade::runtime::end("rom/pls153a_epr.u7"))
#define profrom_27_start (::arcade::runtime::begin("rom/pls153a_gam.u10"))
#define profrom_27_begin (::arcade::runtime::begin("rom/pls153a_gam.u10"))
#define profrom_27_end (::arcade::runtime::end("rom/pls153a_gam.u10"))
#define profrom_28_start (::arcade::runtime::begin("rom/pls153a_gam.u11"))
#define profrom_28_begin (::arcade::runtime::begin("rom/pls153a_gam.u11"))
#define profrom_28_end (::arcade::runtime::end("rom/pls153a_gam.u11"))
#define profrom_29_start (::arcade::runtime::begin("rom/pls153a_gam.u5"))
#define profrom_29_begin (::arcade::runtime::begin("rom/pls153a_gam.u5"))
#define profrom_29_end (::arcade::runtime::end("rom/pls153a_gam.u5"))
#define profrom_30_start (::arcade::runtime::begin("rom/pls153a_scr.u19"))
#define profrom_30_begin (::arcade::runtime::begin("rom/pls153a_scr.u19"))
#define profrom_30_end (::arcade::runtime::end("rom/pls153a_scr.u19"))
#define profrom_31_start (::arcade::runtime::begin("rom/pls153a_scr.u39"))
#define profrom_31_begin (::arcade::runtime::begin("rom/pls153a_scr.u39"))
#define profrom_31_end (::arcade::runtime::end("rom/pls153a_scr.u39"))
#define profrom_32_start (::arcade::runtime::begin("rom/pls153a_scr.u55"))
#define profrom_32_begin (::arcade::runtime::begin("rom/pls153a_scr.u55"))
#define profrom_32_end (::arcade::runtime::end("rom/pls153a_scr.u55"))
#include "EmbeddedProfessorPacROM.h"
#include "RomSet.h"
#include <vector>






































namespace board_professorpacman {
bool loadEmbeddedProfessorPacROM(RomSet& romSet, std::string& error) {
    std::vector<RomMemoryFile> files;
    files.push_back(RomMemoryFile{"pps1", profrom_0_start, 0x2000});
    files.push_back(RomMemoryFile{"pps2", profrom_1_start, 0x2000});
    files.push_back(RomMemoryFile{"pps3", profrom_2_start, 0x2000});
    files.push_back(RomMemoryFile{"pps4", profrom_3_start, 0x2000});
    files.push_back(RomMemoryFile{"pps5", profrom_4_start, 0x2000});
    files.push_back(RomMemoryFile{"pps6", profrom_5_start, 0x2000});
    files.push_back(RomMemoryFile{"pps7", profrom_6_start, 0x2000});
    files.push_back(RomMemoryFile{"pps8", profrom_7_start, 0x2000});
    files.push_back(RomMemoryFile{"pps9", profrom_8_start, 0x2000});
    files.push_back(RomMemoryFile{"ppq1", profrom_9_start, 0x4000});
    files.push_back(RomMemoryFile{"ppq2", profrom_10_start, 0x4000});
    files.push_back(RomMemoryFile{"ppq3", profrom_11_start, 0x4000});
    files.push_back(RomMemoryFile{"ppq4", profrom_12_start, 0x4000});
    files.push_back(RomMemoryFile{"ppq5", profrom_13_start, 0x4000});
    files.push_back(RomMemoryFile{"ppq6", profrom_14_start, 0x4000});
    files.push_back(RomMemoryFile{"ppq7", profrom_15_start, 0x4000});
    files.push_back(RomMemoryFile{"ppq8", profrom_16_start, 0x4000});
    files.push_back(RomMemoryFile{"ppq9", profrom_17_start, 0x4000});
    files.push_back(RomMemoryFile{"ppq10", profrom_18_start, 0x4000});
    files.push_back(RomMemoryFile{"ppq11", profrom_19_start, 0x4000});
    files.push_back(RomMemoryFile{"ppq12", profrom_20_start, 0x4000});
    files.push_back(RomMemoryFile{"ppq13", profrom_21_start, 0x4000});
    files.push_back(RomMemoryFile{"ppq14", profrom_22_start, 0x4000});
    files.push_back(RomMemoryFile{"pls153a_cpu.u12", profrom_23_start, 0xeb});
    files.push_back(RomMemoryFile{"pls153a_cpu.u16", profrom_24_start, 0xeb});
    files.push_back(RomMemoryFile{"pls153a_epr.u6", profrom_25_start, 0xeb});
    files.push_back(RomMemoryFile{"pls153a_epr.u7", profrom_26_start, 0xeb});
    files.push_back(RomMemoryFile{"pls153a_gam.u10", profrom_27_start, 0xeb});
    files.push_back(RomMemoryFile{"pls153a_gam.u11", profrom_28_start, 0xeb});
    files.push_back(RomMemoryFile{"pls153a_gam.u5", profrom_29_start, 0xeb});
    files.push_back(RomMemoryFile{"pls153a_scr.u19", profrom_30_start, 0xeb});
    files.push_back(RomMemoryFile{"pls153a_scr.u39", profrom_31_start, 0xeb});
    files.push_back(RomMemoryFile{"pls153a_scr.u55", profrom_32_start, 0xeb});
    return romSet.loadMemory(files, "embedded://ProfessorPacmanArcade", error);
}
}
