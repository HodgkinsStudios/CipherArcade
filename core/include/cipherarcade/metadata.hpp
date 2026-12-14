#pragma once
#include <cipherarcade/export.h>
#include <string>
#include <utility>
namespace arcade {
// Physical display aspect (not necessarily the raw framebuffer dimensions).
CA_API std::pair<int,int> displayAspect(const std::string& game, int width, int height);
}
