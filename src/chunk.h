#pragma once
#include "block.h"
#include "chunk_mesh.h"
#include <glm/glm.hpp>
#include <mutex>
#include <atomic>
#include <functional>

constexpr int CHUNK_SIZE = 16;

class World;

class Chunk {
public:
    glm::ivec3 chunkPos; // position in chunk coordinates
    BlockType blocks[CHUNK_SIZE][CHUNK_SIZE][CHUNK_SIZE];

    enum class State { Unloaded, Generated, Meshing, Meshed, Ready };
    std::atomic<State> state{State::Unloaded};
    std::atomic<bool> needsRemesh{false};

    // Mesh data built in worker thread
    MeshData opaqueMeshData;
    MeshData waterMeshData;
    std::mutex meshDataMutex;

    // GPU meshes (main thread only)
    ChunkMesh opaqueMesh;
    ChunkMesh waterMesh;

    Chunk(glm::ivec3 pos);
    ~Chunk();

    BlockType getBlock(int x, int y, int z) const;
    void setBlock(int x, int y, int z, BlockType type);
    bool inBounds(int x, int y, int z) const;

    glm::vec3 worldPos() const {
        return glm::vec3(chunkPos) * float(CHUNK_SIZE);
    }

    // Build mesh data (can be called from worker thread)
    // getNeighborBlock: function to get block from neighboring chunks
    using NeighborFunc = std::function<BlockType(int wx, int wy, int wz)>;
    void buildMesh(NeighborFunc getWorldBlock);

    // Upload mesh data to GPU (must be called from main thread)
    void uploadMesh();

    void destroyMesh();

private:
    void addFace(MeshData& mesh, const glm::vec3& pos,
                 int face, int texIndex, float light,
                 const NeighborFunc& getWorldBlock);
    float calcAO(const glm::vec3& pos, int face, int corner,
                 const NeighborFunc& getWorldBlock);
};
