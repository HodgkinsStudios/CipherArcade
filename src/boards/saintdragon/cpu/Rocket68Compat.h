#pragma once
#include "../core/Types.h"
#ifdef STDRAGON_STUB_CORES
#include <cstring>
struct M68kCpu { int irq_level=0; board_saintdragon::u32 pc=0; int target_cycles=0; int cycles_remaining=0; };
using M68kRead8Callback=board_saintdragon::u8(*)(M68kCpu*,board_saintdragon::u32); using M68kRead16Callback=board_saintdragon::u16(*)(M68kCpu*,board_saintdragon::u32); using M68kRead32Callback=board_saintdragon::u32(*)(M68kCpu*,board_saintdragon::u32);
using M68kWrite8Callback=void(*)(M68kCpu*,board_saintdragon::u32,board_saintdragon::u8); using M68kWrite16Callback=void(*)(M68kCpu*,board_saintdragon::u32,board_saintdragon::u16); using M68kWrite32Callback=void(*)(M68kCpu*,board_saintdragon::u32,board_saintdragon::u32);
inline void m68k_init(M68kCpu*c,board_saintdragon::u8*,board_saintdragon::u32){*c=M68kCpu();} inline void m68k_reset(M68kCpu*){} inline int m68k_execute(M68kCpu*c,int n){c->target_cycles+=n;c->cycles_remaining=0;return n;} inline int m68k_cycles_run(M68kCpu*c){return c->target_cycles-c->cycles_remaining;} inline void m68k_set_irq(M68kCpu*c,int l){c->irq_level=l;}
inline void m68k_set_read8_callback(M68kCpu*,M68kRead8Callback){} inline void m68k_set_read16_callback(M68kCpu*,M68kRead16Callback){} inline void m68k_set_read32_callback(M68kCpu*,M68kRead32Callback){} inline void m68k_set_write8_callback(M68kCpu*,M68kWrite8Callback){} inline void m68k_set_write16_callback(M68kCpu*,M68kWrite16Callback){} inline void m68k_set_write32_callback(M68kCpu*,M68kWrite32Callback){}
#else
// Rocket68 is C11; make its public alignment spelling consumable by C++14.
#ifndef _Alignas
#define _Alignas(x) alignas(x)
#define STDRAGON_UNDEF_ALIGNAS 1
#endif
extern "C" {
#include "../thirdparty/rocket68/include/m68k.h"
}
#ifdef STDRAGON_UNDEF_ALIGNAS
#undef _Alignas
#undef STDRAGON_UNDEF_ALIGNAS
#endif
#endif
