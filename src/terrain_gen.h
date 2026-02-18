#pragma once
#include "block.h"
#include "chunk.h"
#include <FastNoiseLite.h>

enum class Biome {
    Plains,
    Mountains,
    Desert,
    Forest,
    Tundra
};

class TerrainGenerator {
public:
    TerrainGenerator(int seed);
    void generateChunk(Chunk& chunk);

private:
    int seed;
    FastNoiseLite heightNoise;
    FastNoiseLite detailNoise;
    FastNoiseLite temperatureNoise;
    FastNoiseLite moistureNoise;
    FastNoiseLite caveNoise;
    FastNoiseLite treeNoise;

    Biome getBiome(float temperature, float moisture) const;
    int getHeight(int wx, int wz, Biome biome) const;
    bool isCave(int wx, int wy, int wz) const;
    bool shouldPlaceTree(int wx, int wz, Biome biome) const;
    void placeTree(Chunk& chunk, int lx, int ly, int lz, Biome biome);
};
