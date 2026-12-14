#pragma once
// Created by Jacob Hodgkins
#include <cstddef>
#include "../core/Types.h"
namespace board_xevious {
struct McuBlob { const char* name; const unsigned char* data; std::size_t size; u32 crc32; const char* sha1; };
extern const McuBlob kEmbeddedNamcoMcuFirmware[];
extern const std::size_t kEmbeddedNamcoMcuFirmwareCount;
const McuBlob* findEmbeddedNamcoMcuFirmware(const char* name);
}
