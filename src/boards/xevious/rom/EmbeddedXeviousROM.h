#pragma once
// Created by Jacob Hodgkins
#include <cstddef>
#include "../core/Types.h"
namespace board_xevious {
struct RomBlob { const char* name; const unsigned char* data; std::size_t size; u32 crc32; };
extern const RomBlob kEmbeddedXeviousRoms[];
extern const std::size_t kEmbeddedXeviousRomCount;
const RomBlob* findEmbeddedXeviousRom(const char* name);
}
