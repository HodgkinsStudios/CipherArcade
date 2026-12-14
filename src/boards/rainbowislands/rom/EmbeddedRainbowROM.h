#pragma once
#include "../core/Types.h"
#include <cstddef>
namespace board_rainbowislands { struct EmbeddedRomFile { const char* name; const u8* data; std::size_t size; }; const EmbeddedRomFile* rainbowFiles(); extern const std::size_t kEmbeddedRainbowFileCount; }
