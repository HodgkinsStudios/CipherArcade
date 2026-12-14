#pragma once
#include "../core/Types.h"
#include <cstddef>
namespace board_burgertime {
struct EmbeddedRomFile { const char* name; const u8* data; std::size_t size; };
const EmbeddedRomFile* embeddedBurgerTimeRomFiles(std::size_t& count);
}
