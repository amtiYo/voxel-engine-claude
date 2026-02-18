#include <glad/gl.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <iostream>
#include <string>
#include <cmath>

#include "camera.h"
#include "world.h"
#include "renderer.h"
#include "physics.h"
#include "raycast.h"
#include "block.h"

// Globals for GLFW callbacks
Camera gCamera;
float gLastMouseX = 0, gLastMouseY = 0;
bool gFirstMouse = true;
bool gKeys[512] = {};
bool gMouseButtons[8] = {};
bool gMouseJustPressed[8] = {};

void mouseCallback(GLFWwindow* window, double xpos, double ypos) {
    float x = static_cast<float>(xpos);
    float y = static_cast<float>(ypos);
    if (gFirstMouse) {
        gLastMouseX = x;
        gLastMouseY = y;
        gFirstMouse = false;
    }
    gCamera.processMouseMovement(x - gLastMouseX, y - gLastMouseY);
    gLastMouseX = x;
    gLastMouseY = y;
}

void keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    if (key < 0 || key >= 512) return;
    if (action == GLFW_PRESS) gKeys[key] = true;
    if (action == GLFW_RELEASE) gKeys[key] = false;

    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);
}

void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods) {
    if (button < 0 || button >= 8) return;
    if (action == GLFW_PRESS) {
        gMouseButtons[button] = true;
        gMouseJustPressed[button] = true;
    }
    if (action == GLFW_RELEASE) gMouseButtons[button] = false;
}

void framebufferSizeCallback(GLFWwindow* window, int width, int height) {
    glViewport(0, 0, width, height);
}

// Simple crosshair rendering
struct CrosshairRenderer {
    GLuint vao = 0, vbo = 0;
    Shader shader;

    void init(const std::string& shaderDir) {
        shader.load(shaderDir + "/line.vert", shaderDir + "/line.frag");

        float size = 0.02f;
        float verts[] = {
            -size, 0.0f, 0.0f,   size, 0.0f, 0.0f,
            0.0f, -size, 0.0f,   0.0f, size, 0.0f,
        };

        glGenVertexArrays(1, &vao);
        glGenBuffers(1, &vbo);
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, sizeof(verts), verts, GL_STATIC_DRAW);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), nullptr);
        glEnableVertexAttribArray(0);
        glBindVertexArray(0);
    }

    void draw() {
        shader.use();
        glm::mat4 identity(1.0f);
        shader.setMat4("uMVP", identity);
        shader.setVec3("uColor", glm::vec3(1.0f));
        glBindVertexArray(vao);
        glLineWidth(2.0f);
        glDrawArrays(GL_LINES, 0, 4);
        glBindVertexArray(0);
    }

    void destroy() {
        if (vao) glDeleteVertexArrays(1, &vao);
        if (vbo) glDeleteBuffers(1, &vbo);
    }
};

int main(int argc, char* argv[]) {
    int seed = 42;
    if (argc > 1) {
        seed = std::atoi(argv[1]);
    }

    // Init GLFW
    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW" << std::endl;
        return -1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
    glfwWindowHint(GLFW_SAMPLES, 4);

    GLFWwindow* window = glfwCreateWindow(1280, 720, "Voxel Engine", nullptr, nullptr);
    if (!window) {
        std::cerr << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);
    glfwSetCursorPosCallback(window, mouseCallback);
    glfwSetKeyCallback(window, keyCallback);
    glfwSetMouseButtonCallback(window, mouseButtonCallback);
    glfwSetFramebufferSizeCallback(window, framebufferSizeCallback);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    glfwSwapInterval(1); // vsync

    // Init GLAD
    int version = gladLoadGL(glfwGetProcAddress);
    if (!version) {
        std::cerr << "Failed to initialize GLAD" << std::endl;
        return -1;
    }
    std::cout << "OpenGL " << GLAD_VERSION_MAJOR(version) << "."
              << GLAD_VERSION_MINOR(version) << std::endl;

    // Get executable directory for shader path
    std::string shaderDir = "shaders";

    // Init systems
    Renderer renderer;
    if (!renderer.init(shaderDir)) {
        std::cerr << "Failed to initialize renderer" << std::endl;
        return -1;
    }

    World world(seed, 6);
    Physics physics;
    CrosshairRenderer crosshair;
    crosshair.init(shaderDir);

    gCamera.position = glm::vec3(0.0f, 80.0f, 0.0f);
    gCamera.updateVectors();

    // Block selection
    BlockType selectedBlock = BlockType::Stone;
    const BlockType placeableBlocks[] = {
        BlockType::Stone, BlockType::Dirt, BlockType::Grass,
        BlockType::Sand, BlockType::Wood, BlockType::Leaves,
        BlockType::Snow, BlockType::Water, BlockType::Bedrock,
    };
    int numPlaceable = sizeof(placeableBlocks) / sizeof(placeableBlocks[0]);

    float lastTime = (float)glfwGetTime();
    int frameCount = 0;
    float fpsTimer = 0.0f;

    // Main loop
    while (!glfwWindowShouldClose(window)) {
        float currentTime = (float)glfwGetTime();
        float dt = currentTime - lastTime;
        lastTime = currentTime;
        dt = std::min(dt, 0.05f); // clamp dt

        // FPS counter
        frameCount++;
        fpsTimer += dt;
        if (fpsTimer >= 1.0f) {
            std::string title = "Voxel Engine | FPS: " + std::to_string(frameCount) +
                                " | Seed: " + std::to_string(seed);
            glfwSetWindowTitle(window, title.c_str());
            frameCount = 0;
            fpsTimer = 0.0f;
        }

        glfwPollEvents();

        // Toggle fly mode with F
        static bool fWasPressed = false;
        if (gKeys[GLFW_KEY_F] && !fWasPressed) {
            physics.flyMode = !physics.flyMode;
            physics.velocity = glm::vec3(0);
            std::cout << (physics.flyMode ? "Fly mode" : "Walk mode") << std::endl;
        }
        fWasPressed = gKeys[GLFW_KEY_F];

        // Block selection with number keys
        for (int i = 0; i < numPlaceable && i < 9; i++) {
            if (gKeys[GLFW_KEY_1 + i]) {
                selectedBlock = placeableBlocks[i];
            }
        }

        // Physics update
        physics.update(gCamera, world, dt,
                      gKeys[GLFW_KEY_W], gKeys[GLFW_KEY_S],
                      gKeys[GLFW_KEY_A], gKeys[GLFW_KEY_D],
                      gKeys[GLFW_KEY_SPACE],
                      gKeys[GLFW_KEY_LEFT_SHIFT]);

        // World update
        world.update(gCamera.position);
        world.processMainThreadTasks();

        // Raycasting
        RaycastResult rayResult = raycast(world, gCamera.position,
                                          gCamera.front, 8.0f);

        // Block interaction
        if (gMouseJustPressed[GLFW_MOUSE_BUTTON_LEFT] && rayResult.hit) {
            world.setBlock(rayResult.blockPos.x, rayResult.blockPos.y,
                          rayResult.blockPos.z, BlockType::Air);
        }
        if (gMouseJustPressed[GLFW_MOUSE_BUTTON_RIGHT] && rayResult.hit) {
            world.setBlock(rayResult.prevPos.x, rayResult.prevPos.y,
                          rayResult.prevPos.z, selectedBlock);
        }

        // Clear just-pressed state
        for (int i = 0; i < 8; i++) gMouseJustPressed[i] = false;

        // Render
        int width, height;
        glfwGetFramebufferSize(window, &width, &height);
        if (width > 0 && height > 0) {
            float aspect = (float)width / (float)height;
            renderer.render(world, gCamera, aspect, currentTime);

            // Block highlight
            if (rayResult.hit) {
                glm::mat4 vp = gCamera.getProjectionMatrix(aspect) *
                               gCamera.getViewMatrix();
                renderer.renderBlockHighlight(
                    glm::vec3(rayResult.blockPos), vp);
            }

            // Crosshair
            glDisable(GL_DEPTH_TEST);
            crosshair.draw();
            glEnable(GL_DEPTH_TEST);
        }

        glfwSwapBuffers(window);
    }

    // Cleanup
    crosshair.destroy();
    renderer.destroy();
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
