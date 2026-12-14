#pragma once
#include "arcade.hpp"
#include <stdexcept>
namespace arcade::runtime {
inline thread_local const RomSet* current=nullptr;
struct Scope {const RomSet* previous; explicit Scope(const RomSet& r):previous(current){current=&r;} ~Scope(){current=previous;} Scope(const Scope&)=delete;};
inline const Bytes& chip(const char* name){if(!current)throw std::logic_error("ROM loader outside verified context");return current->at(name);}
inline const unsigned char* begin(const char* name){return chip(name).data();}
inline const unsigned char* end(const char* name){auto& b=chip(name);return b.data()+b.size();}
}
