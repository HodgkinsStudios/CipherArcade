#include "KingBallSoundBus.h"
#include "KingBallAudio.h"
#include <algorithm>
namespace board_kingballoon {
KingBallSoundBus::KingBallSoundBus():audio_(0),latch_(0xff){rom_.fill(0xff);ram_.fill(0);}
bool KingBallSoundBus::installROM(const std::vector<u8>& r){if(r.size()!=rom_.size())return false;std::copy(r.begin(),r.end(),rom_.begin());return true;}
void KingBallSoundBus::powerOnReset(){ram_.fill(0);reset();}
void KingBallSoundBus::reset(){latch_=0xff;if(audio_)audio_->writeSpeechDAC(8);}
u8 KingBallSoundBus::read8(u16 a){
    a&=0x3fff;
    // King & Balloon sound map: reads 0000-1fff are ROM. The RAM occupies the
    // same decoded low 1K only for writes. 2000-3fff is unmapped/high.
    if(a<0x2000)return rom_[a];
    return 0xff;
}
void KingBallSoundBus::write8(u16 a,u8 v){
    a&=0x3fff;
    // 0000-03ff mirrored by 1c00 => writable only throughout 0000-1fff.
    if(a<0x2000)ram_[a&0x03ff]=v;
}
u8 KingBallSoundBus::ioRead(u16){return latch_;}
void KingBallSoundBus::ioWrite(u16,u8 v){if(audio_)audio_->writeSpeechDAC(v>>4);}
}
