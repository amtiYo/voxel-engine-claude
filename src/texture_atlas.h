#pragma once
#include <glad/gl.h>

class TextureAtlas {
public:
    GLuint textureID = 0;
    static constexpr int TILE_SIZE = 16;
    static constexpr int TILES_PER_ROW = 16;
    static constexpr int ATLAS_SIZE = TILE_SIZE * TILES_PER_ROW; // 256

    void generate();
    void bind(int unit = 0) const;
    void destroy();

private:
    void drawTile(unsigned char* atlas, int index,
                  unsigned char r, unsigned char g, unsigned char b,
                  int noiseAmount = 20, int pattern = 0);
};
