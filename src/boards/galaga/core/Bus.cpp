#include "Bus.h"
#include "Emulator.h"
namespace board_galaga {
u8 Bus::read8(u16 a){ return owner_.busRead(cpu_index_,a); }
void Bus::write8(u16 a,u8 v){ owner_.busWrite(cpu_index_,a,v); }
}
