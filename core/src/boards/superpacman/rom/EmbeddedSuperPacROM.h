// Created by Jacob Hodgkins
#pragma once
#include "../core/Types.h"
#include <cstddef>
namespace board_superpacman {
struct EmbeddedRomFile { const char* name; const u8* data; std::size_t size; u32 crc32; };
const EmbeddedRomFile* embeddedSuperPacFiles(std::size_t& count);
}
