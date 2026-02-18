#pragma once
#include <glad/gl.h>
#include <vector>
#include <cstdint>

struct ChunkVertex {
    float x, y, z;
    float u, v;
    float ao;
    float light;
};

struct MeshData {
    std::vector<ChunkVertex> vertices;
    std::vector<uint32_t> indices;

    void clear() { vertices.clear(); indices.clear(); }
    bool empty() const { return vertices.empty(); }
};

struct ChunkMesh {
    GLuint vao = 0, vbo = 0, ebo = 0;
    uint32_t indexCount = 0;

    void upload(const MeshData& data) {
        if (!vao) {
            glGenVertexArrays(1, &vao);
            glGenBuffers(1, &vbo);
            glGenBuffers(1, &ebo);
        }
        glBindVertexArray(vao);

        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER,
            data.vertices.size() * sizeof(ChunkVertex),
            data.vertices.data(), GL_DYNAMIC_DRAW);

        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER,
            data.indices.size() * sizeof(uint32_t),
            data.indices.data(), GL_DYNAMIC_DRAW);

        // position
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(ChunkVertex),
            (void*)offsetof(ChunkVertex, x));
        glEnableVertexAttribArray(0);
        // texcoord
        glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(ChunkVertex),
            (void*)offsetof(ChunkVertex, u));
        glEnableVertexAttribArray(1);
        // ao
        glVertexAttribPointer(2, 1, GL_FLOAT, GL_FALSE, sizeof(ChunkVertex),
            (void*)offsetof(ChunkVertex, ao));
        glEnableVertexAttribArray(2);
        // light
        glVertexAttribPointer(3, 1, GL_FLOAT, GL_FALSE, sizeof(ChunkVertex),
            (void*)offsetof(ChunkVertex, light));
        glEnableVertexAttribArray(3);

        glBindVertexArray(0);
        indexCount = static_cast<uint32_t>(data.indices.size());
    }

    void draw() const {
        if (indexCount == 0) return;
        glBindVertexArray(vao);
        glDrawElements(GL_TRIANGLES, indexCount, GL_UNSIGNED_INT, nullptr);
        glBindVertexArray(0);
    }

    void destroy() {
        if (vao) { glDeleteVertexArrays(1, &vao); vao = 0; }
        if (vbo) { glDeleteBuffers(1, &vbo); vbo = 0; }
        if (ebo) { glDeleteBuffers(1, &ebo); ebo = 0; }
        indexCount = 0;
    }
};
