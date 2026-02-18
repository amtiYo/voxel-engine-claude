#include "texture_atlas.h"
#include <cstdlib>
#include <cstring>
#include <algorithm>

// Simple deterministic hash for noise
static int hashNoise(int x, int y, int seed) {
    int h = seed;
    h ^= x * 374761393;
    h ^= y * 668265263;
    h = (h ^ (h >> 13)) * 1274126177;
    return h;
}

void TextureAtlas::drawTile(unsigned char* atlas, int index,
                            unsigned char r, unsigned char g, unsigned char b,
                            int noiseAmount, int pattern) {
    int tx = index % TILES_PER_ROW;
    int ty = index / TILES_PER_ROW;

    for (int py = 0; py < TILE_SIZE; py++) {
        for (int px = 0; px < TILE_SIZE; px++) {
            int ax = tx * TILE_SIZE + px;
            int ay = ty * TILE_SIZE + py;
            int pixelIdx = (ay * ATLAS_SIZE + ax) * 4;

            int nr = r, ng = g, nb = b, na = 255;
            int noise = (hashNoise(px, py, index * 17 + 42) & 0xFF) % (noiseAmount * 2 + 1) - noiseAmount;

            switch (pattern) {
                case 0: // solid with noise
                    nr = std::clamp(nr + noise, 0, 255);
                    ng = std::clamp(ng + noise, 0, 255);
                    nb = std::clamp(nb + noise, 0, 255);
                    break;
                case 1: // grass side: green top 4px, brown rest
                    if (py < 4) {
                        nr = std::clamp(80 + noise, 0, 255);
                        ng = std::clamp(160 + noise, 0, 255);
                        nb = std::clamp(60 + noise, 0, 255);
                    } else {
                        nr = std::clamp(139 + noise, 0, 255);
                        ng = std::clamp(105 + noise, 0, 255);
                        nb = std::clamp(75 + noise, 0, 255);
                    }
                    break;
                case 2: // wood top: rings
                {
                    float cx = px - 7.5f, cy = py - 7.5f;
                    float dist = cx*cx + cy*cy;
                    int ring = (int)(dist) % 6 < 3 ? 15 : -15;
                    nr = std::clamp(nr + ring + noise/2, 0, 255);
                    ng = std::clamp(ng + ring + noise/2, 0, 255);
                    nb = std::clamp(nb + ring + noise/2, 0, 255);
                    break;
                }
                case 3: // wood side: vertical lines
                {
                    int stripe = (px % 4 < 2) ? 10 : -10;
                    nr = std::clamp(nr + stripe + noise/2, 0, 255);
                    ng = std::clamp(ng + stripe + noise/2, 0, 255);
                    nb = std::clamp(nb + stripe + noise/2, 0, 255);
                    break;
                }
                case 4: // leaves: some transparent pixels
                    nr = std::clamp(nr + noise, 0, 255);
                    ng = std::clamp(ng + noise, 0, 255);
                    nb = std::clamp(nb + noise, 0, 255);
                    if ((hashNoise(px, py, index * 31) & 0xF) < 3) {
                        na = 0;
                    }
                    break;
                case 5: // water
                    nr = std::clamp(nr + noise/2, 0, 255);
                    ng = std::clamp(ng + noise/2, 0, 255);
                    nb = std::clamp(nb + noise/2, 0, 255);
                    na = 160;
                    break;
            }

            atlas[pixelIdx + 0] = (unsigned char)nr;
            atlas[pixelIdx + 1] = (unsigned char)ng;
            atlas[pixelIdx + 2] = (unsigned char)nb;
            atlas[pixelIdx + 3] = (unsigned char)na;
        }
    }
}

void TextureAtlas::generate() {
    int size = ATLAS_SIZE * ATLAS_SIZE * 4;
    unsigned char* data = new unsigned char[size];
    memset(data, 0, size);

    // Index 0: Grass top
    drawTile(data, 0, 80, 170, 55, 20, 0);
    // Index 1: Grass side
    drawTile(data, 1, 0, 0, 0, 15, 1);
    // Index 2: Dirt
    drawTile(data, 2, 139, 105, 75, 20, 0);
    // Index 3: Stone
    drawTile(data, 3, 128, 128, 128, 25, 0);
    // Index 4: Sand
    drawTile(data, 4, 210, 200, 150, 15, 0);
    // Index 5: Water
    drawTile(data, 5, 40, 100, 200, 20, 5);
    // Index 6: Wood top
    drawTile(data, 6, 160, 120, 70, 10, 2);
    // Index 7: Wood side
    drawTile(data, 7, 150, 110, 60, 10, 3);
    // Index 8: Leaves
    drawTile(data, 8, 50, 140, 40, 25, 4);
    // Index 9: Snow
    drawTile(data, 9, 240, 245, 255, 8, 0);
    // Index 10: Bedrock
    drawTile(data, 10, 60, 60, 60, 20, 0);

    glGenTextures(1, &textureID);
    glBindTexture(GL_TEXTURE_2D, textureID);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, ATLAS_SIZE, ATLAS_SIZE,
                 0, GL_RGBA, GL_UNSIGNED_BYTE, data);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    delete[] data;
}

void TextureAtlas::bind(int unit) const {
    glActiveTexture(GL_TEXTURE0 + unit);
    glBindTexture(GL_TEXTURE_2D, textureID);
}

void TextureAtlas::destroy() {
    if (textureID) {
        glDeleteTextures(1, &textureID);
        textureID = 0;
    }
}
