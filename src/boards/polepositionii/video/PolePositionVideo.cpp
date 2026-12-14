// Created by Jacob Hodgkins
// Pole Position video implementation based on the documented Namco hardware
// behaviour. ROM graphics, road logic and PROM lookups are predecoded once so
// the render loop stays hardware-faithful without repeating immutable decode
// work every frame.
#include "PolePositionVideo.h"
#include <algorithm>

namespace board_polepositionii {

u8 PolePositionVideo::bitAt(const u8* data,std::size_t bytes,std::size_t bitIndex){
    if((bitIndex>>3)>=bytes)return 0;
    return static_cast<u8>((data[bitIndex>>3]>>(7-(bitIndex&7)))&1);
}

PolePositionVideo::PolePositionVideo():rom_(0){reset();}
void PolePositionVideo::reset(){
    chacl_=false;scroll_=roadVScroll_=0;palette_.fill(0);vertical_.fill(0);
    alphaLut_.fill(0);bgLut_.fill(0);spriteLut_.fill(0);roadLut_.fill(0);
    decodedChars_.fill(0);decodedTiles_.fill(0);decodedSmallSprites_.fill(0);decodedBigSprites_.fill(0);decodedRoad_.fill(0);
    framebuffer_.assign(NativeWidth*NativeHeight,0xff000000u);
}

void PolePositionVideo::decodeGraphics(){
    if(!rom_)return;
    const int xo8[8]={0,1,2,3,64,65,66,67};
    for(int code=0;code<512;++code)for(int y=0;y<8;++y)for(int x=0;x<8;++x){
        const std::size_t base=std::size_t(code)*128+std::size_t(y)*8+xo8[x];
        // MAME's gfx_layout assigns the first listed plane to the most-significant
        // decoded pen bit.  Pole Position's layouts are {0,4} for 2bpp, so
        // offset 0 is pen bit 1 and offset 4 is pen bit 0.  Keeping this bit
        // significance exact is essential because the palette lookup PROMs
        // interpret the resulting pen value directly.
        decodedChars_[code*64+y*8+x]=static_cast<u8>((bitAt(rom_->chars.data(),rom_->chars.size(),base)<<1)|bitAt(rom_->chars.data(),rom_->chars.size(),base+4));
        decodedTiles_[code*64+y*8+x]=static_cast<u8>((bitAt(rom_->tiles.data(),rom_->tiles.size(),base)<<1)|bitAt(rom_->tiles.data(),rom_->tiles.size(),base+4));
    }
    const std::size_t shalf=rom_->sprites.size()/2,bhalf=rom_->bigsprites.size()/2;
    for(int code=0;code<128;++code){
        for(int y=0;y<16;++y)for(int x=0;x<16;++x){
            const int xo=(x/4)*8+(x&3);const std::size_t base=std::size_t(code)*512+std::size_t(y)*32+xo;
            decodedSmallSprites_[code*256+y*16+x]=static_cast<u8>((bitAt(rom_->sprites.data(),rom_->sprites.size(),base)<<3)|(bitAt(rom_->sprites.data(),rom_->sprites.size(),base+4)<<2)|(bitAt(rom_->sprites.data(),rom_->sprites.size(),shalf*8+base)<<1)|bitAt(rom_->sprites.data(),rom_->sprites.size(),shalf*8+base+4));
        }
        for(int y=0;y<32;++y)for(int x=0;x<32;++x){
            const int xo=(x/4)*8+(x&3);const std::size_t base=std::size_t(code)*2048+std::size_t(y)*64+xo;
            decodedBigSprites_[code*1024+y*32+x]=static_cast<u8>((bitAt(rom_->bigsprites.data(),rom_->bigsprites.size(),base)<<3)|(bitAt(rom_->bigsprites.data(),rom_->bigsprites.size(),base+4)<<2)|(bitAt(rom_->bigsprites.data(),rom_->bigsprites.size(),bhalf*8+base)<<1)|bitAt(rom_->bigsprites.data(),rom_->bigsprites.size(),bhalf*8+base+4));
        }
    }
}

void PolePositionVideo::decodeRoad(){
    if(!rom_)return;
    // This is the same 8-pixel road counter/carry network used at runtime by
    // the board. Only the scanline phase and aligned X chunk address feed the
    // road ROMs; horizontal scroll, palette and /CE blanking remain live RAM
    // state and therefore stay in render().
    for(int y=0;y<128;++y){
        for(int chunk=0;chunk<64;++chunk){
            const int ro=(y<<6)+chunk;
            const int control=rom_->road[ro];
            const int b1=rom_->road[0x2000+ro];
            const int b2=rom_->road[0x4000+((ro&0x0fff)|((ro&0x1000)>>1))];
            int roadValue=control&63;
            const int carryIn=control>>7;
            u8* out=&decodedRoad_[(y*64+chunk)*8];
            for(int p=0,bit=8;bit>0;--bit,++p){
                int bits=((b1>>bit)&1)+(((b2>>bit)&1)<<1);
                if(!carryIn&&bits)++bits;
                out[p]=static_cast<u8>(roadValue&63);
                roadValue+=bits;
            }
        }
    }
}

void PolePositionVideo::setROM(const PolePositionROM* rom){
    rom_=rom;if(!rom_)return;
    for(int i=0;i<128;++i){
        const auto component=[&](int off){const u8 v=rom_->proms[off+i];return 0x0e*((v>>0)&1)+0x1f*((v>>1)&1)+0x43*((v>>2)&1)+0x8f*((v>>3)&1);};
        palette_[i]=0xff000000u|(u32(component(0))<<16)|(u32(component(0x100))<<8)|u32(component(0x200));
    }
    for(int i=0;i<256;++i)vertical_[i]=rom_->proms[0x500+i]|(u16(rom_->proms[0x600+i])<<4)|(u16(rom_->proms[0x700+i])<<8);
    for(int color=0;color<128;++color)for(int pen=0;pen<4;++pen){
        const int prom=rom_->proms[0x300+(color&63)*4+pen]&15;
        alphaLut_[color*4+pen]=(prom==15)?0u:palette_[((color&64)?0x60:0x20)+prom];
    }
    for(int color=0;color<64;++color)for(int pen=0;pen<4;++pen)bgLut_[color*4+pen]=palette_[rom_->proms[0x400+color*4+pen]&15];
    for(int color=0;color<128;++color)for(int pen=0;pen<16;++pen){
        const int prom=rom_->proms[0x0c00+(color&63)*16+pen]&15;
        spriteLut_[color*16+pen]=(prom==15)?0u:palette_[((color&64)?0x50:0x10)+prom];
    }
    for(int color=0;color<16;++color)for(int pen=0;pen<64;++pen)roadLut_[color*64+pen]=palette_[0x40+(rom_->proms[0x800+color*64+pen]&15)];
    decodeGraphics();
    decodeRoad();
}

void PolePositionVideo::render(const std::array<u16,0x800>& sprite,const std::array<u16,0x400>& road,const std::array<u16,0x400>& alpha,const std::array<u16,0x800>& view){
    if(!rom_)return;

    // Scrolling 64x16 background, visible on the upper half only. TILEMAP_SCAN_COLS
    // means each 8-pixel source span shares one view-RAM word; fetch that word
    // once rather than once per destination pixel.
    for(int y=16;y<128;++y){
        u32* dst=&framebuffer_[(y-16)*NativeWidth];
        const int tileY=y>>3;
        const int py=y&7;
        int wx=scroll_&0x1ff;
        int x=0;
        while(x<NativeWidth){
            const int px=wx&7;
            const int count=std::min(8-px,NativeWidth-x);
            const int index=((wx>>3)*16+tileY)&0x3ff;
            const u16 word=view[index];
            const int code=(word&0xff)|((word&0x4000)>>6);
            const u32* colors=&bgLut_[((word>>8)&63)*4];
            const u8* src=&decodedTiles_[code*64+py*8+px];
            for(int i=0;i<count;++i)dst[x+i]=colors[src[i]];
            x+=count;
            wx=(wx+count)&0x1ff;
        }
    }

    // Dedicated road generator. The immutable ROM bit/carry network is decoded
    // once in decodeRoad(); RAM-driven vscroll, palette, xscroll and /CE blanking
    // remain live here exactly as on the hardware.
    for(int y=128;y<240;++y){
        u8 scanline[264];
        u8* dest=scanline;
        const int yoff=((vertical_[y]+roadVScroll_)>>3)&0x1ff;
        const u32* colors=&roadLut_[(road[yoff]&15)*64];
        int xoff=road[0x380+(y&0x7f)]&0x3ff;
        const int xscroll=xoff&7;
        xoff&=~7;
        for(int chunk=0;chunk<33;++chunk,xoff+=8){
            if(xoff&0x200){
                for(int i=0;i<8;++i)*dest++=0;
            }else{
                const int chunkIndex=(xoff&0x1f8)>>3;
                const u8* src=&decodedRoad_[(((y&0x7f)*64)+chunkIndex)*8];
                for(int i=0;i<8;++i)*dest++=src[i];
            }
        }
        u32* dst=&framebuffer_[(y-16)*NativeWidth];
        const u8* src=&scanline[xscroll];
        for(int x=0;x<NativeWidth;++x)dst[x]=colors[src[x]];
    }

    // 64 hardware-scaled motion objects.
    for(int n=0;n<64;++n){
        const int pb=0x380+n*2,sb=0x780+n*2;
        const int sx=(sprite[pb+1]&0x3ff)-0x40+4;
        const int sy=512-(sprite[pb]&0x1ff)+1; // one-scanline object buffer delay
        const int sizeX=(sprite[sb+1]>>8)&63,sizeY=(sprite[sb]>>8)&63,code=sprite[sb]&0x7f;
        const bool flip=(sprite[sb]&0x80)!=0,big=(sprite[sb]&0x8000)!=0;
        int color=sprite[sb+1]&63;if(sy>=128)color|=64;
        const u32* colors=&spriteLut_[color*16];
        const int sourceWidth=big?32:16;
        const int sourceHeight=big?32:16;
        const int flipXor=flip?(sourceWidth-1):0;
        const int sourceStride=sourceWidth;
        const std::size_t codeBase=big?std::size_t(code)*1024:std::size_t(code)*256;
        const u8* decoded=big?decodedBigSprites_.data():decodedSmallSprites_.data();
        for(int sourceY=0;sourceY<=sizeY;++sourceY){
            const int dy=(sy+sourceY)&0x1ff;
            if(dy<16||dy>=240)continue;
            int decodedY=rom_->scalelut[(sourceY<<6)+sizeY]&31;
            if(!big)decodedY>>=1;
            if(decodedY>=sourceHeight)continue; // defensive only; valid PROM data never reaches this
            const u8* src=decoded+codeBase+decodedY*sourceStride;
            int dx=sx&0x3ff,acc=0,srcOff=0;
            const int clocks=big?64:32;
            for(int count=clocks;count>0;--count){
                if(dx<NativeWidth){
                    const int srcX=(srcOff>>1)^flipXor;
                    const u32 c=colors[src[srcX]];
                    if(c)framebuffer_[(dy-16)*NativeWidth+dx]=c;
                }
                ++srcOff;
                acc+=1+sizeX;
                if(acc&0x40){acc&=63;dx=(dx+1)&0x3ff;}
            }
        }
    }

    // Alphanumeric layer overlays everything. TILEMAP_SCAN_ROWS means a whole
    // 8x8 destination cell shares one alpha-RAM word, so decode per tile rather
    // than repeating the word/code/color calculation for all 64 pixels.
    for(int tileY=2;tileY<30;++tileY){
        const bool lowerHalf=tileY>=16;
        const int screenY=tileY*8-16;
        for(int tileX=0;tileX<32;++tileX){
            const int index=tileY*32+tileX;
            const u16 word=alpha[index];
            int code=(word&0xff)|((word&0x4000)>>6);
            int color=(word>>8)&63;
            if(!chacl_){code&=255;color=0;}
            if(lowerHalf)color|=64;
            const u32* colors=&alphaLut_[color*4];
            const u8* tile=&decodedChars_[code*64];
            const int screenX=tileX*8;
            for(int py=0;py<8;++py){
                u32* dst=&framebuffer_[(screenY+py)*NativeWidth+screenX];
                const u8* src=tile+py*8;
                for(int px=0;px<8;++px){
                    const u32 c=colors[src[px]];
                    if(c)dst[px]=c;
                }
            }
        }
    }
}

} // namespace board_polepositionii
