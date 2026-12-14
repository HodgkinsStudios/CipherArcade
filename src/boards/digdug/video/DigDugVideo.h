#pragma once

#include "../core/Types.h"
#include <array>
#include <vector>

namespace board_digdug {

struct DigDugVideoStateSnapshot {
    std::array<u8,8> latch;
    std::vector<u32> framebuffer;
};

class Bus;

class DigDugVideo {
public:
    static const int NativeWidth = 224;
    static const int NativeHeight = 288;
    static const int RawWidth = 288;
    static const int RawHeight = 224;

    DigDugVideo();
    void connectBus(const Bus* bus) { bus_ = bus; }
    void reset();

    void setCharacterROM(const std::vector<u8>& rom);
    void setSpriteROM(const std::vector<u8>& rom);
    void setBackgroundROM(const std::vector<u8>& rom);
    void setBackgroundMapROM(const std::vector<u8>& rom);
    void setPalettePROM(const std::vector<u8>& prom);
    void setSpriteLookupPROM(const std::vector<u8>& prom);
    void setBackgroundLookupPROM(const std::vector<u8>& prom);
    void setLatches(const std::array<u8,8>& latch);

    void renderFrame();
    const std::vector<u32>& framebuffer() const { return framebuffer_; }
    const std::array<u32,32>& indirectPalette() const { return palette_; }
    DigDugVideoStateSnapshot captureState() const;
    bool restoreState(const DigDugVideoStateSnapshot& state);
    bool restoreDisplayFramebuffer(const std::vector<u32>& framebuffer);
    u64 frameHash() const;

private:
    static int tilemapIndex(int col, int row);
    static int bit(const std::vector<u8>& data, int bitIndex);
    int charPixel(int code, int x, int y) const;
    int bgPixel(int code, int x, int y) const;
    int spritePixel(int code, int x, int y) const;
    u32 indirectColor(int index) const;
    void drawBackground(std::vector<u32>& raw) const;
    void drawForeground(std::vector<u32>& raw) const;
    void drawSprites(std::vector<u32>& raw) const;
    void drawSpriteTile(std::vector<u32>& raw, int code, int color, int sx, int sy, bool flipx, bool flipy) const;
    void rotateToNative(const std::vector<u32>& raw);

    const Bus* bus_;
    std::vector<u8> char_rom_, sprite_rom_, bg_rom_, bgmap_rom_;
    std::vector<u8> palette_prom_, sprite_lookup_, bg_lookup_;
    std::array<u32,32> palette_;
    std::array<u8,8> latch_;
    std::vector<u32> framebuffer_;
};

} // namespace board_digdug
