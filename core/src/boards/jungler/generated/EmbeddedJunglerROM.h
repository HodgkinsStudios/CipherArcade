#pragma once
#include <cstddef>
#include <cstdint>
namespace jungler_embedded {struct RomView {const char* name;const std::uint8_t* data;std::size_t size;std::uint32_t crc32;const char* sha1;};const RomView* find(const char* name);}
