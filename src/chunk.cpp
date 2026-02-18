#include "chunk.h"
#include <cstring>

// Face vertices: 4 corners per face, 6 faces
// Each corner: dx, dy, dz (offset from block position)
static const float faceVertices[6][4][3] = {
    // +X (right)
    {{1,0,0}, {1,1,0}, {1,1,1}, {1,0,1}},
    // -X (left)
    {{0,0,1}, {0,1,1}, {0,1,0}, {0,0,0}},
    // +Y (top)
    {{0,1,1}, {1,1,1}, {1,1,0}, {0,1,0}},
    // -Y (bottom)
    {{0,0,0}, {1,0,0}, {1,0,1}, {0,0,1}},
    // +Z (front)
    {{1,0,1}, {1,1,1}, {0,1,1}, {0,0,1}},
    // -Z (back)
    {{0,0,0}, {0,1,0}, {1,1,0}, {1,0,0}},
};

// Normal direction per face (for neighbor check)
static const int faceNormals[6][3] = {
    {1,0,0}, {-1,0,0}, {0,1,0}, {0,-1,0}, {0,0,1}, {0,0,-1}
};

// Face light levels (directional shading)
static const float faceLights[6] = {
    0.8f, 0.8f, 1.0f, 0.5f, 0.7f, 0.7f
};

// AO neighbor offsets for each face and corner
// For each face vertex, check 3 neighbors: side1, side2, corner
static const int aoOffsets[6][4][3][3] = {
    // +X face
    {{{1,0,-1},{1,-1,0},{1,-1,-1}}, {{1,0,-1},{1,1,0},{1,1,-1}},
     {{1,0,1},{1,1,0},{1,1,1}}, {{1,0,1},{1,-1,0},{1,-1,1}}},
    // -X face
    {{{-1,0,1},{-1,-1,0},{-1,-1,1}}, {{-1,0,1},{-1,1,0},{-1,1,1}},
     {{-1,0,-1},{-1,1,0},{-1,1,-1}}, {{-1,0,-1},{-1,-1,0},{-1,-1,-1}}},
    // +Y face
    {{{0,1,1},{-1,1,0},{-1,1,1}}, {{0,1,1},{1,1,0},{1,1,1}},
     {{0,1,-1},{1,1,0},{1,1,-1}}, {{0,1,-1},{-1,1,0},{-1,1,-1}}},
    // -Y face
    {{{0,-1,-1},{-1,-1,0},{-1,-1,-1}}, {{0,-1,-1},{1,-1,0},{1,-1,-1}},
     {{0,-1,1},{1,-1,0},{1,-1,1}}, {{0,-1,1},{-1,-1,0},{-1,-1,1}}},
    // +Z face
    {{{1,0,1},{0,-1,1},{1,-1,1}}, {{1,0,1},{0,1,1},{1,1,1}},
     {{-1,0,1},{0,1,1},{-1,1,1}}, {{-1,0,1},{0,-1,1},{-1,-1,1}}},
    // -Z face
    {{{-1,0,-1},{0,-1,-1},{-1,-1,-1}}, {{-1,0,-1},{0,1,-1},{-1,1,-1}},
     {{1,0,-1},{0,1,-1},{1,1,-1}}, {{1,0,-1},{0,-1,-1},{1,-1,-1}}},
};

// Texture atlas: 16 tiles per row, each tile 16x16 pixels in 256x256 atlas
static const int ATLAS_TILES = 16;

static void getTexCoords(int texIndex, int corner, float& u, float& v) {
    int tx = texIndex % ATLAS_TILES;
    int ty = texIndex / ATLAS_TILES;
    float tileSize = 1.0f / ATLAS_TILES;
    // Small inset to prevent bleeding
    float eps = 0.001f;

    float u0 = tx * tileSize + eps;
    float v0 = ty * tileSize + eps;
    float u1 = (tx + 1) * tileSize - eps;
    float v1 = (ty + 1) * tileSize - eps;

    switch (corner) {
        case 0: u = u0; v = v1; break;
        case 1: u = u0; v = v0; break;
        case 2: u = u1; v = v0; break;
        case 3: u = u1; v = v1; break;
    }
}

Chunk::Chunk(glm::ivec3 pos) : chunkPos(pos) {
    memset(blocks, 0, sizeof(blocks));
}

Chunk::~Chunk() {
    destroyMesh();
}

BlockType Chunk::getBlock(int x, int y, int z) const {
    if (!inBounds(x, y, z)) return BlockType::Air;
    return blocks[x][y][z];
}

void Chunk::setBlock(int x, int y, int z, BlockType type) {
    if (inBounds(x, y, z)) {
        blocks[x][y][z] = type;
        needsRemesh = true;
    }
}

bool Chunk::inBounds(int x, int y, int z) const {
    return x >= 0 && x < CHUNK_SIZE && y >= 0 && y < CHUNK_SIZE && z >= 0 && z < CHUNK_SIZE;
}

float Chunk::calcAO(const glm::vec3& pos, int face, int corner,
                    const NeighborFunc& getWorldBlock) {
    int wx = static_cast<int>(pos.x);
    int wy = static_cast<int>(pos.y);
    int wz = static_cast<int>(pos.z);

    const auto& offsets = aoOffsets[face][corner];
    bool side1 = isBlockSolid(getWorldBlock(wx + offsets[0][0], wy + offsets[0][1], wz + offsets[0][2]));
    bool side2 = isBlockSolid(getWorldBlock(wx + offsets[1][0], wy + offsets[1][1], wz + offsets[1][2]));
    bool cornerBlock = isBlockSolid(getWorldBlock(wx + offsets[2][0], wy + offsets[2][1], wz + offsets[2][2]));

    int ao;
    if (side1 && side2) {
        ao = 0;
    } else {
        ao = 3 - (side1 + side2 + cornerBlock);
    }
    return ao / 3.0f;
}

void Chunk::addFace(MeshData& mesh, const glm::vec3& pos,
                    int face, int texIndex, float light,
                    const NeighborFunc& getWorldBlock) {
    uint32_t baseIdx = static_cast<uint32_t>(mesh.vertices.size());

    float ao[4];
    for (int i = 0; i < 4; i++) {
        ao[i] = calcAO(pos, face, i, getWorldBlock);
    }

    for (int i = 0; i < 4; i++) {
        ChunkVertex vert;
        vert.x = pos.x + faceVertices[face][i][0];
        vert.y = pos.y + faceVertices[face][i][1];
        vert.z = pos.z + faceVertices[face][i][2];
        getTexCoords(texIndex, i, vert.u, vert.v);
        vert.ao = ao[i];
        vert.light = light;
        mesh.vertices.push_back(vert);
    }

    // Fix AO anisotropy: flip quad diagonal if needed
    if (ao[0] + ao[2] > ao[1] + ao[3]) {
        mesh.indices.push_back(baseIdx + 0);
        mesh.indices.push_back(baseIdx + 1);
        mesh.indices.push_back(baseIdx + 2);
        mesh.indices.push_back(baseIdx + 0);
        mesh.indices.push_back(baseIdx + 2);
        mesh.indices.push_back(baseIdx + 3);
    } else {
        mesh.indices.push_back(baseIdx + 1);
        mesh.indices.push_back(baseIdx + 2);
        mesh.indices.push_back(baseIdx + 3);
        mesh.indices.push_back(baseIdx + 1);
        mesh.indices.push_back(baseIdx + 3);
        mesh.indices.push_back(baseIdx + 0);
    }
}

void Chunk::buildMesh(NeighborFunc getWorldBlock) {
    MeshData opaque, water;

    glm::vec3 origin = worldPos();

    for (int x = 0; x < CHUNK_SIZE; x++) {
        for (int y = 0; y < CHUNK_SIZE; y++) {
            for (int z = 0; z < CHUNK_SIZE; z++) {
                BlockType block = blocks[x][y][z];
                if (block == BlockType::Air) continue;

                const BlockInfo& info = getBlockInfo(block);
                int wx = static_cast<int>(origin.x) + x;
                int wy = static_cast<int>(origin.y) + y;
                int wz = static_cast<int>(origin.z) + z;
                glm::vec3 wpos(wx, wy, wz);

                bool isWater = (block == BlockType::Water);
                MeshData& targetMesh = isWater ? water : opaque;

                for (int face = 0; face < 6; face++) {
                    int nx = wx + faceNormals[face][0];
                    int ny = wy + faceNormals[face][1];
                    int nz = wz + faceNormals[face][2];

                    BlockType neighbor = getWorldBlock(nx, ny, nz);

                    // Skip face if neighbor is same type or (for opaque) neighbor is opaque
                    if (isWater) {
                        if (neighbor == BlockType::Water) continue;
                    } else {
                        if (isBlockOpaque(neighbor)) continue;
                    }

                    int texIndex;
                    if (face == 2) texIndex = info.texTop;       // +Y
                    else if (face == 3) texIndex = info.texBottom; // -Y
                    else texIndex = info.texSide;

                    addFace(targetMesh, wpos, face, texIndex,
                           faceLights[face], getWorldBlock);
                }
            }
        }
    }

    std::lock_guard<std::mutex> lock(meshDataMutex);
    opaqueMeshData = std::move(opaque);
    waterMeshData = std::move(water);
}

void Chunk::uploadMesh() {
    std::lock_guard<std::mutex> lock(meshDataMutex);
    if (!opaqueMeshData.empty()) {
        opaqueMesh.upload(opaqueMeshData);
    } else {
        opaqueMesh.destroy();
    }
    if (!waterMeshData.empty()) {
        waterMesh.upload(waterMeshData);
    } else {
        waterMesh.destroy();
    }
    opaqueMeshData.clear();
    waterMeshData.clear();
}

void Chunk::destroyMesh() {
    opaqueMesh.destroy();
    waterMesh.destroy();
}
