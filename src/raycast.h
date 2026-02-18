#pragma once
#include "world.h"
#include <glm/glm.hpp>

struct RaycastResult {
    bool hit = false;
    glm::ivec3 blockPos;
    glm::ivec3 prevPos;     // position before hit (for block placement)
    glm::ivec3 normal;
    float distance = 0.0f;
};

// DDA raycasting through voxel grid
RaycastResult raycast(World& world, const glm::vec3& origin,
                      const glm::vec3& direction, float maxDist = 8.0f);
