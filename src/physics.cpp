#include "physics.h"
#include <cmath>
#include <algorithm>

bool Physics::checkCollision(const glm::vec3& pos, World& world) {
    float hw = playerWidth / 2.0f;
    // Check all blocks the player AABB overlaps
    int minX = (int)std::floor(pos.x - hw);
    int maxX = (int)std::floor(pos.x + hw);
    int minY = (int)std::floor(pos.y);
    int maxY = (int)std::floor(pos.y + playerHeight);
    int minZ = (int)std::floor(pos.z - hw);
    int maxZ = (int)std::floor(pos.z + hw);

    for (int x = minX; x <= maxX; x++) {
        for (int y = minY; y <= maxY; y++) {
            for (int z = minZ; z <= maxZ; z++) {
                if (isBlockSolid(world.getBlock(x, y, z))) {
                    // AABB overlap check
                    if (pos.x + hw > x && pos.x - hw < x + 1 &&
                        pos.y + playerHeight > y && pos.y < y + 1 &&
                        pos.z + hw > z && pos.z - hw < z + 1) {
                        return true;
                    }
                }
            }
        }
    }
    return false;
}

glm::vec3 Physics::resolveCollision(const glm::vec3& oldPos, const glm::vec3& newPos, World& world) {
    glm::vec3 result = oldPos;

    // Resolve each axis independently
    // X axis
    glm::vec3 testX = glm::vec3(newPos.x, oldPos.y, oldPos.z);
    if (!checkCollision(testX, world)) {
        result.x = newPos.x;
    } else {
        velocity.x = 0;
    }

    // Y axis
    glm::vec3 testY = glm::vec3(result.x, newPos.y, oldPos.z);
    if (!checkCollision(testY, world)) {
        result.y = newPos.y;
        onGround = false;
    } else {
        if (velocity.y < 0) onGround = true;
        velocity.y = 0;
    }

    // Z axis
    glm::vec3 testZ = glm::vec3(result.x, result.y, newPos.z);
    if (!checkCollision(testZ, world)) {
        result.z = newPos.z;
    } else {
        velocity.z = 0;
    }

    return result;
}

void Physics::update(Camera& camera, World& world, float dt,
                     bool moveForward, bool moveBack,
                     bool moveLeft, bool moveRight,
                     bool jump, bool sprint) {
    float speed = camera.speed * (sprint ? 1.8f : 1.0f);

    if (flyMode) {
        glm::vec3 move(0.0f);
        if (moveForward) move += camera.front;
        if (moveBack) move -= camera.front;
        if (moveLeft) move -= camera.right;
        if (moveRight) move += camera.right;
        if (jump) move.y += 1.0f;

        if (glm::length(move) > 0.001f) {
            move = glm::normalize(move) * speed * (sprint ? 3.0f : 1.0f);
        }
        camera.position += move * dt;
        return;
    }

    // Walking mode
    glm::vec3 moveDir(0.0f);
    glm::vec3 flatFront = glm::normalize(glm::vec3(camera.front.x, 0.0f, camera.front.z));
    glm::vec3 flatRight = glm::normalize(glm::vec3(camera.right.x, 0.0f, camera.right.z));

    if (moveForward) moveDir += flatFront;
    if (moveBack) moveDir -= flatFront;
    if (moveLeft) moveDir -= flatRight;
    if (moveRight) moveDir += flatRight;

    if (glm::length(moveDir) > 0.001f) {
        moveDir = glm::normalize(moveDir) * speed;
    }

    velocity.x = moveDir.x;
    velocity.z = moveDir.z;

    // Gravity
    velocity.y -= gravity * dt;
    velocity.y = std::max(velocity.y, -terminalVelocity);

    // Jump
    if (jump && onGround) {
        velocity.y = jumpSpeed;
        onGround = false;
    }

    // Position is at feet
    glm::vec3 feetPos = camera.position - glm::vec3(0, eyeHeight, 0);
    glm::vec3 newFeetPos = feetPos + velocity * dt;

    feetPos = resolveCollision(feetPos, newFeetPos, world);
    camera.position = feetPos + glm::vec3(0, eyeHeight, 0);
}
