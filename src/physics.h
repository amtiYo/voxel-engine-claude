#pragma once
#include "world.h"
#include "camera.h"
#include <glm/glm.hpp>

class Physics {
public:
    glm::vec3 velocity{0.0f};
    bool onGround = false;
    bool flyMode = true;

    float gravity = 20.0f;
    float jumpSpeed = 8.0f;
    float terminalVelocity = 50.0f;

    // Player dimensions
    float playerWidth = 0.6f;
    float playerHeight = 1.8f;
    float eyeHeight = 1.6f;

    void update(Camera& camera, World& world, float dt,
                bool moveForward, bool moveBack,
                bool moveLeft, bool moveRight,
                bool jump, bool sprint);

private:
    bool checkCollision(const glm::vec3& pos, World& world);
    glm::vec3 resolveCollision(const glm::vec3& oldPos, const glm::vec3& newPos, World& world);
};
