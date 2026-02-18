#include "world.h"
#include <algorithm>
#include <cmath>

World::World(int seed, int renderDistance)
    : seed(seed), renderDistance(renderDistance), terrainGen(seed) {
    int numWorkers = std::max(1, (int)std::thread::hardware_concurrency() - 1);
    numWorkers = std::min(numWorkers, 4);
    for (int i = 0; i < numWorkers; i++) {
        workers.emplace_back(&World::workerLoop, this);
    }
}

World::~World() {
    running = false;
    taskCV.notify_all();
    for (auto& t : workers) {
        if (t.joinable()) t.join();
    }
}

void World::workerLoop() {
    while (running) {
        std::function<void()> task;
        {
            std::unique_lock<std::mutex> lock(taskMutex);
            taskCV.wait(lock, [this] { return !taskQueue.empty() || !running; });
            if (!running && taskQueue.empty()) return;
            task = std::move(taskQueue.front());
            taskQueue.pop();
        }
        task();
    }
}

glm::ivec3 World::worldToChunk(const glm::vec3& pos) const {
    return glm::ivec3(
        (int)std::floor(pos.x / CHUNK_SIZE),
        (int)std::floor(pos.y / CHUNK_SIZE),
        (int)std::floor(pos.z / CHUNK_SIZE)
    );
}

glm::ivec3 World::worldToChunk(int wx, int wy, int wz) const {
    return glm::ivec3(
        (int)std::floor((float)wx / CHUNK_SIZE),
        (int)std::floor((float)wy / CHUNK_SIZE),
        (int)std::floor((float)wz / CHUNK_SIZE)
    );
}

void World::update(const glm::vec3& playerPos) {
    glm::ivec3 playerChunk = worldToChunk(playerPos);

    if (playerChunk == lastPlayerChunk) return;
    lastPlayerChunk = playerChunk;

    // Determine vertical range of chunks to load
    int minY = 0;
    int maxY = 7; // 0-127 blocks height in 16-high chunks

    // Load chunks in range
    for (int x = -renderDistance; x <= renderDistance; x++) {
        for (int z = -renderDistance; z <= renderDistance; z++) {
            // Circular distance check
            if (x*x + z*z > renderDistance * renderDistance) continue;

            for (int y = minY; y <= maxY; y++) {
                glm::ivec3 cp = glm::ivec3(playerChunk.x + x, y, playerChunk.z + z);
                std::shared_lock<std::shared_mutex> lock(chunksMutex);
                if (chunks.find(cp) == chunks.end()) {
                    lock.unlock();
                    scheduleChunkLoad(cp);
                }
            }
        }
    }

    // Unload distant chunks
    std::vector<glm::ivec3> toRemove;
    {
        std::shared_lock<std::shared_mutex> lock(chunksMutex);
        for (auto& [pos, chunk] : chunks) {
            int dx = pos.x - playerChunk.x;
            int dz = pos.z - playerChunk.z;
            if (dx*dx + dz*dz > (renderDistance + 2) * (renderDistance + 2)) {
                toRemove.push_back(pos);
            }
        }
    }
    if (!toRemove.empty()) {
        std::unique_lock<std::shared_mutex> lock(chunksMutex);
        for (auto& pos : toRemove) {
            auto it = chunks.find(pos);
            if (it != chunks.end()) {
                it->second->destroyMesh();
                chunks.erase(it);
            }
        }
    }
}

void World::scheduleChunkLoad(const glm::ivec3& pos) {
    // Create chunk and insert into map
    auto chunk = std::make_shared<Chunk>(pos);
    {
        std::unique_lock<std::shared_mutex> lock(chunksMutex);
        if (chunks.count(pos)) return; // already loaded
        chunks[pos] = chunk;
    }

    // Queue generation task
    {
        std::lock_guard<std::mutex> lock(taskMutex);
        taskQueue.push([this, chunk]() {
            terrainGen.generateChunk(*chunk);
            chunk->state = Chunk::State::Generated;
            scheduleChunkMesh(chunk);
        });
    }
    taskCV.notify_one();
}

void World::scheduleChunkMesh(std::shared_ptr<Chunk> chunk) {
    {
        std::lock_guard<std::mutex> lock(taskMutex);
        taskQueue.push([this, chunk]() {
            chunk->state = Chunk::State::Meshing;

            auto getWorldBlock = [this](int wx, int wy, int wz) -> BlockType {
                return this->getBlock(wx, wy, wz);
            };
            chunk->buildMesh(getWorldBlock);
            chunk->state = Chunk::State::Meshed;
            chunk->needsRemesh = false;

            // Queue for GPU upload on main thread
            std::lock_guard<std::mutex> ulock(uploadMutex);
            uploadQueue.push(chunk);
        });
    }
    taskCV.notify_one();
}

void World::processMainThreadTasks() {
    // Upload meshes to GPU (max N per frame to avoid stalls)
    int maxUploads = 8;
    while (maxUploads > 0) {
        std::shared_ptr<Chunk> chunk;
        {
            std::lock_guard<std::mutex> lock(uploadMutex);
            if (uploadQueue.empty()) break;
            chunk = uploadQueue.front();
            uploadQueue.pop();
        }
        chunk->uploadMesh();
        chunk->state = Chunk::State::Ready;
        maxUploads--;
    }

    // Check for chunks needing remesh
    std::shared_lock<std::shared_mutex> lock(chunksMutex);
    for (auto& [pos, chunk] : chunks) {
        if (chunk->needsRemesh && chunk->state == Chunk::State::Ready) {
            chunk->needsRemesh = false;
            scheduleChunkMesh(chunk);
        }
    }
}

BlockType World::getBlock(int wx, int wy, int wz) {
    glm::ivec3 cp = worldToChunk(wx, wy, wz);
    std::shared_lock<std::shared_mutex> lock(chunksMutex);
    auto it = chunks.find(cp);
    if (it == chunks.end()) return BlockType::Air;
    auto& chunk = it->second;
    if (chunk->state < Chunk::State::Generated) return BlockType::Air;

    int lx = ((wx % CHUNK_SIZE) + CHUNK_SIZE) % CHUNK_SIZE;
    int ly = ((wy % CHUNK_SIZE) + CHUNK_SIZE) % CHUNK_SIZE;
    int lz = ((wz % CHUNK_SIZE) + CHUNK_SIZE) % CHUNK_SIZE;
    return chunk->blocks[lx][ly][lz];
}

void World::setBlock(int wx, int wy, int wz, BlockType type) {
    glm::ivec3 cp = worldToChunk(wx, wy, wz);
    std::shared_lock<std::shared_mutex> lock(chunksMutex);
    auto it = chunks.find(cp);
    if (it == chunks.end()) return;
    auto& chunk = it->second;

    int lx = ((wx % CHUNK_SIZE) + CHUNK_SIZE) % CHUNK_SIZE;
    int ly = ((wy % CHUNK_SIZE) + CHUNK_SIZE) % CHUNK_SIZE;
    int lz = ((wz % CHUNK_SIZE) + CHUNK_SIZE) % CHUNK_SIZE;
    chunk->blocks[lx][ly][lz] = type;
    chunk->needsRemesh = true;

    // Also remesh neighboring chunks if block is on edge
    if (lx == 0) { auto n = chunks.find(cp + glm::ivec3(-1,0,0)); if (n != chunks.end()) n->second->needsRemesh = true; }
    if (lx == CHUNK_SIZE-1) { auto n = chunks.find(cp + glm::ivec3(1,0,0)); if (n != chunks.end()) n->second->needsRemesh = true; }
    if (ly == 0) { auto n = chunks.find(cp + glm::ivec3(0,-1,0)); if (n != chunks.end()) n->second->needsRemesh = true; }
    if (ly == CHUNK_SIZE-1) { auto n = chunks.find(cp + glm::ivec3(0,1,0)); if (n != chunks.end()) n->second->needsRemesh = true; }
    if (lz == 0) { auto n = chunks.find(cp + glm::ivec3(0,0,-1)); if (n != chunks.end()) n->second->needsRemesh = true; }
    if (lz == CHUNK_SIZE-1) { auto n = chunks.find(cp + glm::ivec3(0,0,1)); if (n != chunks.end()) n->second->needsRemesh = true; }
}

std::shared_ptr<Chunk> World::getChunk(const glm::ivec3& pos) {
    std::shared_lock<std::shared_mutex> lock(chunksMutex);
    auto it = chunks.find(pos);
    if (it != chunks.end()) return it->second;
    return nullptr;
}

void World::forEachReadyChunk(const ChunkCallback& callback) {
    std::shared_lock<std::shared_mutex> lock(chunksMutex);
    for (auto& [pos, chunk] : chunks) {
        if (chunk->state == Chunk::State::Ready) {
            callback(*chunk);
        }
    }
}
