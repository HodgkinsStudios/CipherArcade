#pragma once
#include "../core/Types.h"
#include <array>
#include <vector>

namespace board_elevatoraction {

class TaitoSJVideo {
public:
    static const int NativeWidth = 256;
    static const int NativeHeight = 224;

    TaitoSJVideo();
    void reset();
    void setPriorityPROM(const std::vector<u8>& prom);

    void renderFrame(const u8* charRam,
                     const u8* v0, const u8* v1, const u8* v2,
                     const u8* columnScroll,
                     const u8* spriteRam,
                     const u8* paletteRam,
                     const u8* scroll,
                     const u8* colorbank,
                     u8 videoMode,
                     u8 videoPriority,
                     u64 charGeneration,
                     const std::array<u64,3>& vramGeneration,
                     u64 paletteGeneration);

    const std::vector<u32>& framebuffer() const { return framebuffer_; }
    u8 collision(int i) const { return collision_[i & 3]; }
    void clearCollision() { collision_.fill(0); }

private:
    static const int SurfaceSize = 256 * 256;

    u8 rawCharPixel(const u8* ram, int bank, int code, int x, int y) const;
    u8 rawSpritePixel(const u8* ram, int bank, int code, int x, int y) const;
    u8 charPixel(int bank, int code, int x, int y) const;
    u8 spritePixel(int bank, int code, int x, int y) const;

    void rebuildDecodedGraphics(const u8* charRam);
    void rebuildPalette(const u8* paletteRam);
    u32 paletteColor(const u8* paletteRam, int pen) const;

    void buildLayer(int which, const u8* tilemap, int bank, int color, bool flipX, bool flipY);
    bool sampleLayer(const std::vector<u8>& layer, int which, int x, int y,
                     const u8* columnScroll, const u8* scroll,
                     bool flipX, bool flipY, u8& pen) const;
    void buildScrolledLayer(int which, const u8* columnScroll, const u8* scroll,
                            bool flipX, bool flipY, bool enabled);

    bool spriteActive(const u8* spriteRam, int page, int which, u8& sx, u8& sy) const;
    void checkSpriteSpriteCollision(const u8* spriteRam, int page, bool spritesOn);
    void checkSpriteLayerCollision(const u8* spriteRam, int page, u8 videoMode,
                                   bool flipX, bool flipY);
    void renderSprites(const u8* spriteRam, int page, const u8* colorbank,
                       bool flipX, bool flipY, bool spritesOn);

    std::vector<u32> framebuffer_;
    std::vector<u8> layer_[3];
    std::vector<u8> scrolled_[3];
    std::vector<u8> sprite_pen_;
    std::vector<u8> prom_;

    std::array<u8, 2 * 256 * 64> decoded_chars_;
    std::array<u8, 2 * 64 * 256> decoded_sprites_;
    std::array<u32,64> palette_cache_;
    std::array<u8,4> collision_;

    u64 decoded_generation_;
    u64 palette_generation_;
    std::array<u64,3> layer_vram_generation_;
    std::array<int,3> layer_bank_;
    std::array<int,3> layer_color_;
    bool layer_flip_x_;
    bool layer_flip_y_;
    bool layer_state_valid_;
    int order_[32][4];
};

} // namespace board_elevatoraction
