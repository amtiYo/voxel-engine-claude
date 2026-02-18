#include "terrain_gen.h"
#include <cmath>
#include <algorithm>

TerrainGenerator::TerrainGenerator(int seed) : seed(seed) {
    heightNoise.SetSeed(seed);
    heightNoise.SetNoiseType(FastNoiseLite::NoiseType_OpenSimplex2);
    heightNoise.SetFractalType(FastNoiseLite::FractalType_FBm);
    heightNoise.SetFractalOctaves(5);
    heightNoise.SetFrequency(0.005f);

    detailNoise.SetSeed(seed + 1);
    detailNoise.SetNoiseType(FastNoiseLite::NoiseType_OpenSimplex2);
    detailNoise.SetFractalType(FastNoiseLite::FractalType_FBm);
    detailNoise.SetFractalOctaves(3);
    detailNoise.SetFrequency(0.02f);

    temperatureNoise.SetSeed(seed + 100);
    temperatureNoise.SetNoiseType(FastNoiseLite::NoiseType_OpenSimplex2);
    temperatureNoise.SetFrequency(0.002f);

    moistureNoise.SetSeed(seed + 200);
    moistureNoise.SetNoiseType(FastNoiseLite::NoiseType_OpenSimplex2);
    moistureNoise.SetFrequency(0.003f);

    caveNoise.SetSeed(seed + 300);
    caveNoise.SetNoiseType(FastNoiseLite::NoiseType_OpenSimplex2S);
    caveNoise.SetFractalType(FastNoiseLite::FractalType_FBm);
    caveNoise.SetFractalOctaves(3);
    caveNoise.SetFrequency(0.03f);

    treeNoise.SetSeed(seed + 400);
    treeNoise.SetNoiseType(FastNoiseLite::NoiseType_OpenSimplex2);
    treeNoise.SetFrequency(0.5f);
}

Biome TerrainGenerator::getBiome(float temperature, float moisture) const {
    if (temperature < -0.3f) return Biome::Tundra;
    if (temperature > 0.3f && moisture < -0.2f) return Biome::Desert;
    if (temperature > -0.1f && moisture > 0.2f) return Biome::Forest;
    if (temperature > 0.0f && moisture < 0.3f && moisture > -0.2f) return Biome::Plains;
    if (moisture > 0.0f) return Biome::Forest;
    return Biome::Plains;
}

int TerrainGenerator::getHeight(int wx, int wz, Biome biome) const {
    float h = heightNoise.GetNoise((float)wx, (float)wz); // [-1, 1]
    float detail = detailNoise.GetNoise((float)wx, (float)wz); // [-1, 1]

    float baseHeight = 64.0f;
    float amplitude;

    switch (biome) {
        case Biome::Plains:
            amplitude = 8.0f;
            break;
        case Biome::Mountains:
            amplitude = 40.0f;
            h = h * h * (h > 0 ? 1 : -1); // sharper peaks
            break;
        case Biome::Desert:
            amplitude = 6.0f;
            break;
        case Biome::Forest:
            amplitude = 12.0f;
            break;
        case Biome::Tundra:
            amplitude = 10.0f;
            break;
    }

    return static_cast<int>(baseHeight + h * amplitude + detail * 4.0f);
}

bool TerrainGenerator::isCave(int wx, int wy, int wz) const {
    if (wy <= 1 || wy >= 60) return false;
    float n = caveNoise.GetNoise((float)wx, (float)wy, (float)wz);
    return n > 0.5f;
}

bool TerrainGenerator::shouldPlaceTree(int wx, int wz, Biome biome) const {
    if (biome == Biome::Desert) return false;
    float n = treeNoise.GetNoise((float)wx, (float)wz);
    float threshold;
    switch (biome) {
        case Biome::Forest: threshold = 0.6f; break;
        case Biome::Plains: threshold = 0.85f; break;
        case Biome::Tundra: threshold = 0.9f; break;
        default: threshold = 0.95f; break;
    }
    return n > threshold;
}

void TerrainGenerator::placeTree(Chunk& chunk, int lx, int ly, int lz, Biome biome) {
    int trunkHeight = 4 + (seed + lx * 13 + lz * 7) % 3;

    // Trunk
    for (int i = 0; i < trunkHeight; i++) {
        int ty = ly + i;
        if (ty >= 0 && ty < CHUNK_SIZE) {
            chunk.blocks[lx][ty][lz] = BlockType::Wood;
        }
    }

    // Canopy
    BlockType leafType = (biome == Biome::Tundra) ? BlockType::Snow : BlockType::Leaves;
    int canopyStart = ly + trunkHeight - 1;
    int canopyEnd = ly + trunkHeight + 2;

    for (int cy = canopyStart; cy <= canopyEnd; cy++) {
        int radius = (cy < canopyEnd) ? 2 : 1;
        for (int cx = lx - radius; cx <= lx + radius; cx++) {
            for (int cz = lz - radius; cz <= lz + radius; cz++) {
                if (cx < 0 || cx >= CHUNK_SIZE || cy < 0 || cy >= CHUNK_SIZE || cz < 0 || cz >= CHUNK_SIZE)
                    continue;
                if (cx == lx && cz == lz && cy < canopyEnd) continue; // trunk
                // Skip corners for rounder shape
                if (std::abs(cx - lx) == radius && std::abs(cz - lz) == radius && cy == canopyEnd)
                    continue;
                if (chunk.blocks[cx][cy][cz] == BlockType::Air) {
                    chunk.blocks[cx][cy][cz] = leafType;
                }
            }
        }
    }
}

void TerrainGenerator::generateChunk(Chunk& chunk) {
    glm::ivec3 cp = chunk.chunkPos;
    int baseX = cp.x * CHUNK_SIZE;
    int baseY = cp.y * CHUNK_SIZE;
    int baseZ = cp.z * CHUNK_SIZE;

    // First pass: terrain
    for (int x = 0; x < CHUNK_SIZE; x++) {
        for (int z = 0; z < CHUNK_SIZE; z++) {
            int wx = baseX + x;
            int wz = baseZ + z;

            float temp = temperatureNoise.GetNoise((float)wx, (float)wz);
            float moist = moistureNoise.GetNoise((float)wx, (float)wz);

            // Mountains come from extreme noise values
            Biome biome;
            float heightVal = heightNoise.GetNoise((float)wx, (float)wz);
            if (heightVal > 0.4f) {
                biome = Biome::Mountains;
            } else {
                biome = getBiome(temp, moist);
            }

            int surfaceHeight = getHeight(wx, wz, biome);
            int waterLevel = 62;

            for (int y = 0; y < CHUNK_SIZE; y++) {
                int wy = baseY + y;
                BlockType block = BlockType::Air;

                if (wy == 0) {
                    block = BlockType::Bedrock;
                } else if (wy < surfaceHeight - 4) {
                    block = BlockType::Stone;
                } else if (wy < surfaceHeight) {
                    switch (biome) {
                        case Biome::Desert: block = BlockType::Sand; break;
                        case Biome::Tundra: block = BlockType::Dirt; break;
                        default: block = BlockType::Dirt; break;
                    }
                } else if (wy == surfaceHeight) {
                    switch (biome) {
                        case Biome::Desert: block = BlockType::Sand; break;
                        case Biome::Tundra: block = BlockType::Snow; break;
                        case Biome::Mountains:
                            block = (wy > 85) ? BlockType::Snow : BlockType::Stone;
                            break;
                        default: block = BlockType::Grass; break;
                    }
                } else if (wy <= waterLevel && wy > surfaceHeight) {
                    block = BlockType::Water;
                }

                // Caves
                if (block != BlockType::Air && block != BlockType::Water &&
                    block != BlockType::Bedrock && isCave(wx, wy, wz)) {
                    block = BlockType::Air;
                }

                chunk.blocks[x][y][z] = block;
            }
        }
    }

    // Second pass: trees
    for (int x = 2; x < CHUNK_SIZE - 2; x++) {
        for (int z = 2; z < CHUNK_SIZE - 2; z++) {
            int wx = baseX + x;
            int wz = baseZ + z;

            float temp = temperatureNoise.GetNoise((float)wx, (float)wz);
            float moist = moistureNoise.GetNoise((float)wx, (float)wz);
            float heightVal = heightNoise.GetNoise((float)wx, (float)wz);
            Biome biome = (heightVal > 0.4f) ? Biome::Mountains : getBiome(temp, moist);

            if (!shouldPlaceTree(wx, wz, biome)) continue;

            // Find surface in this chunk
            for (int y = CHUNK_SIZE - 1; y >= 0; y--) {
                if (chunk.blocks[x][y][z] == BlockType::Grass ||
                    chunk.blocks[x][y][z] == BlockType::Snow) {
                    if (y + 7 < CHUNK_SIZE) {
                        placeTree(chunk, x, y + 1, z, biome);
                    }
                    break;
                }
            }
        }
    }
}
