// Created by Jacob Hodgkins
#include "CentipedeAudio.h"
#include <algorithm>
namespace board_centipede {
void CentipedeAudio::copySamplesSince(u64 c,std::vector<s16>& o,u64& n)const{
    o.clear();
    if(c<base_)c=base_;
    const u64 end=base_+size_;
    if(c>end)c=end;
    const std::size_t skip=std::size_t(c-base_);
    const std::size_t count=size_-skip;
    o.reserve(count);
    const std::size_t first=(head_+skip)%Capacity;
    const std::size_t firstCount=std::min(count,Capacity-first);
    o.insert(o.end(),samples_.begin()+first,samples_.begin()+first+firstCount);
    if(firstCount<count)o.insert(o.end(),samples_.begin(),samples_.begin()+(count-firstCount));
    n=end;
}
}
