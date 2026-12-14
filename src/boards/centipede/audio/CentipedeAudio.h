// Created by Jacob Hodgkins
#pragma once
#include "../core/Types.h"
#include <vector>
namespace board_centipede {
class CentipedeAudio {
public:
    static constexpr int SampleRate=192000;
    static constexpr std::size_t Capacity=std::size_t(SampleRate)*3;
    CentipedeAudio():samples_(Capacity,0){}
    void reset(){head_=size_=0;base_=0;}
    void push(s16 s){
        if(size_<Capacity){samples_[(head_+size_)%Capacity]=s;++size_;}
        else{samples_[head_]=s;head_=(head_+1)%Capacity;++base_;}
    }
    void copySamplesSince(u64 cursor,std::vector<s16>& out,u64& next)const;
    u64 sampleCursor()const{return base_+size_;}
private:
    std::vector<s16> samples_;
    std::size_t head_=0,size_=0;
    u64 base_=0;
};
}
