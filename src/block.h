#pragma once
#include <cstdint>

enum class BlockType : uint8_t {
    Air = 0,
    Grass,
    Dirt,
    Stone,
    Sand,
    Water,
    Wood,
    Leaves,
    Snow,
    Bedrock,
    COUNT
};

struct BlockInfo {
    int texTop;
    int texSide;
    int texBottom;
    bool solid;
    bool transparent;
};

inline const BlockInfo& getBlockInfo(BlockType type) {
    static const BlockInfo info[] = {
        // texTop, texSide, texBottom, solid, transparent
        {0, 0, 0, false, true},   // Air
        {0, 1, 2, true,  false},  // Grass (top=grass, side=grass_side, bottom=dirt)
        {2, 2, 2, true,  false},  // Dirt
        {3, 3, 3, true,  false},  // Stone
        {4, 4, 4, true,  false},  // Sand
        {5, 5, 5, false, true},   // Water
        {6, 7, 6, true,  false},  // Wood (top=wood_top, side=wood_side, bottom=wood_top)
        {8, 8, 8, true,  true},   // Leaves
        {9, 9, 9, true,  false},  // Snow
        {10,10,10,true,  false},  // Bedrock
    };
    return info[static_cast<int>(type)];
}

inline bool isBlockSolid(BlockType type) {
    return getBlockInfo(type).solid;
}

inline bool isBlockTransparent(BlockType type) {
    return getBlockInfo(type).transparent;
}

inline bool isBlockOpaque(BlockType type) {
    return type != BlockType::Air && !getBlockInfo(type).transparent;
}
