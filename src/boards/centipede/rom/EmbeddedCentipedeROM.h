// Created by Jacob Hodgkins
#pragma once
#include <cstddef>
#include "../core/Types.h"
namespace board_centipede { struct EmbeddedFile {const char* name; const u8* data; std::size_t size;}; const EmbeddedFile* embeddedCentipedeFiles(std::size_t& count); }
