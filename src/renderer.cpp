#include "renderer.h"
#include <glm/gtc/matrix_transform.hpp>

bool Renderer::init(const std::string& shaderDir) {
    if (!chunkShader.load(shaderDir + "/chunk.vert", shaderDir + "/chunk.frag")) {
        return false;
    }
    if (!waterShader.load(shaderDir + "/water.vert", shaderDir + "/water.frag")) {
        return false;
    }
    if (!lineShader.load(shaderDir + "/line.vert", shaderDir + "/line.frag")) {
        return false;
    }

    atlas.generate();
    initHighlightMesh();

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glFrontFace(GL_CCW);

    return true;
}

void Renderer::render(World& world, Camera& camera, float aspect, float time) {
    glClearColor(skyColor.r, skyColor.g, skyColor.b, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glm::mat4 view = camera.getViewMatrix();
    glm::mat4 proj = camera.getProjectionMatrix(aspect);
    glm::mat4 vp = proj * view;

    // Pass 1: Opaque geometry
    chunkShader.use();
    chunkShader.setMat4("uMVP", vp);
    chunkShader.setVec3("uSkyColor", skyColor);
    chunkShader.setFloat("uFogStart", fogStart);
    chunkShader.setFloat("uFogEnd", fogEnd);
    chunkShader.setVec3("uCameraPos", camera.position);
    chunkShader.setInt("uAtlas", 0);
    atlas.bind(0);

    world.forEachReadyChunk([](Chunk& chunk) {
        chunk.opaqueMesh.draw();
    });

    // Pass 2: Water (transparent)
    waterShader.use();
    waterShader.setMat4("uMVP", vp);
    waterShader.setVec3("uSkyColor", skyColor);
    waterShader.setFloat("uFogStart", fogStart);
    waterShader.setFloat("uFogEnd", fogEnd);
    waterShader.setVec3("uCameraPos", camera.position);
    waterShader.setFloat("uTime", time);
    waterShader.setInt("uAtlas", 0);
    atlas.bind(0);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);

    world.forEachReadyChunk([](Chunk& chunk) {
        chunk.waterMesh.draw();
    });

    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}

void Renderer::renderBlockHighlight(const glm::vec3& blockPos, const glm::mat4& vp) {
    lineShader.use();
    glm::mat4 model = glm::translate(glm::mat4(1.0f), blockPos - glm::vec3(0.001f));
    model = glm::scale(model, glm::vec3(1.002f));
    lineShader.setMat4("uMVP", vp * model);
    lineShader.setVec3("uColor", glm::vec3(0.0f, 0.0f, 0.0f));

    glBindVertexArray(highlightVAO);
    glLineWidth(2.0f);
    glDrawArrays(GL_LINES, 0, 24);
    glBindVertexArray(0);
}

void Renderer::initHighlightMesh() {
    // Unit cube wireframe (12 edges = 24 vertices)
    float v[] = {
        0,0,0, 1,0,0,  1,0,0, 1,0,1,  1,0,1, 0,0,1,  0,0,1, 0,0,0,
        0,1,0, 1,1,0,  1,1,0, 1,1,1,  1,1,1, 0,1,1,  0,1,1, 0,1,0,
        0,0,0, 0,1,0,  1,0,0, 1,1,0,  1,0,1, 1,1,1,  0,0,1, 0,1,1,
    };

    glGenVertexArrays(1, &highlightVAO);
    glGenBuffers(1, &highlightVBO);
    glBindVertexArray(highlightVAO);
    glBindBuffer(GL_ARRAY_BUFFER, highlightVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(v), v, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), nullptr);
    glEnableVertexAttribArray(0);
    glBindVertexArray(0);
}

void Renderer::destroy() {
    atlas.destroy();
    if (highlightVAO) { glDeleteVertexArrays(1, &highlightVAO); highlightVAO = 0; }
    if (highlightVBO) { glDeleteBuffers(1, &highlightVBO); highlightVBO = 0; }
}
