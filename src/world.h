#pragma once
#include "chunk.h"
#include "terrain_gen.h"
#include <glm/glm.hpp>
#include <unordered_map>
#include <memory>
#include <shared_mutex>
#include <thread>
#include <queue>
#include <mutex>
#include <condition_variable>
#include <atomic>
#include <functional>

struct IVec3Hash {
    size_t operator()(const glm::ivec3& v) const {
        size_t h = 0;
        h ^= std::hash<int>()(v.x) + 0x9e3779b9 + (h << 6) + (h >> 2);
        h ^= std::hash<int>()(v.y) + 0x9e3779b9 + (h << 6) + (h >> 2);
        h ^= std::hash<int>()(v.z) + 0x9e3779b9 + (h << 6) + (h >> 2);
        return h;
    }
};

class World {
public:
    World(int seed, int renderDistance = 8);
    ~World();

    void update(const glm::vec3& playerPos);
    void processMainThreadTasks();

    BlockType getBlock(int wx, int wy, int wz);
    void setBlock(int wx, int wy, int wz, BlockType type);

    std::shared_ptr<Chunk> getChunk(const glm::ivec3& pos);

    // Iterate over ready chunks for rendering
    using ChunkCallback = std::function<void(Chunk&)>;
    void forEachReadyChunk(const ChunkCallback& callback);

    int getSeed() const { return seed; }

private:
    int seed;
    int renderDistance;
    TerrainGenerator terrainGen;

    std::unordered_map<glm::ivec3, std::shared_ptr<Chunk>, IVec3Hash> chunks;
    std::shared_mutex chunksMutex;

    // Worker threads
    std::vector<std::thread> workers;
    std::queue<std::function<void()>> taskQueue;
    std::mutex taskMutex;
    std::condition_variable taskCV;
    std::atomic<bool> running{true};

    // Chunks ready for GPU upload (main thread)
    std::queue<std::shared_ptr<Chunk>> uploadQueue;
    std::mutex uploadMutex;

    glm::ivec3 lastPlayerChunk{INT_MAX};

    void workerLoop();
    void scheduleChunkLoad(const glm::ivec3& pos);
    void scheduleChunkMesh(std::shared_ptr<Chunk> chunk);
    glm::ivec3 worldToChunk(const glm::vec3& pos) const;
    glm::ivec3 worldToChunk(int wx, int wy, int wz) const;
};
