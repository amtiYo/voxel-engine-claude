#pragma once
#include "shader.h"
#include "texture_atlas.h"
#include "world.h"
#include "camera.h"
#include <glad/gl.h>

class Renderer {
public:
    bool init(const std::string& shaderDir);
    void render(World& world, Camera& camera, float aspect, float time);
    void destroy();

    void renderBlockHighlight(const glm::vec3& blockPos,
                              const glm::mat4& vp);

private:
    Shader chunkShader;
    Shader waterShader;
    Shader lineShader;
    TextureAtlas atlas;

    GLuint highlightVAO = 0, highlightVBO = 0;

    glm::vec3 skyColor{0.53f, 0.81f, 0.92f};
    float fogStart = 80.0f;
    float fogEnd = 128.0f;

    void initHighlightMesh();
};
