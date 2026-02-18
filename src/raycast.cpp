#include "raycast.h"
#include <cmath>

RaycastResult raycast(World& world, const glm::vec3& origin,
                      const glm::vec3& direction, float maxDist) {
    RaycastResult result;

    // Current voxel position
    int x = (int)std::floor(origin.x);
    int y = (int)std::floor(origin.y);
    int z = (int)std::floor(origin.z);

    // Direction signs
    int stepX = (direction.x >= 0) ? 1 : -1;
    int stepY = (direction.y >= 0) ? 1 : -1;
    int stepZ = (direction.z >= 0) ? 1 : -1;

    // Distance along ray to next voxel boundary
    float tMaxX, tMaxY, tMaxZ;
    float tDeltaX, tDeltaY, tDeltaZ;

    if (direction.x != 0) {
        tDeltaX = std::abs(1.0f / direction.x);
        tMaxX = ((stepX > 0 ? (x + 1) : x) - origin.x) / direction.x;
    } else {
        tDeltaX = 1e30f;
        tMaxX = 1e30f;
    }

    if (direction.y != 0) {
        tDeltaY = std::abs(1.0f / direction.y);
        tMaxY = ((stepY > 0 ? (y + 1) : y) - origin.y) / direction.y;
    } else {
        tDeltaY = 1e30f;
        tMaxY = 1e30f;
    }

    if (direction.z != 0) {
        tDeltaZ = std::abs(1.0f / direction.z);
        tMaxZ = ((stepZ > 0 ? (z + 1) : z) - origin.z) / direction.z;
    } else {
        tDeltaZ = 1e30f;
        tMaxZ = 1e30f;
    }

    float dist = 0.0f;
    glm::ivec3 prevPos(x, y, z);

    while (dist < maxDist) {
        BlockType block = world.getBlock(x, y, z);
        if (block != BlockType::Air && block != BlockType::Water) {
            result.hit = true;
            result.blockPos = glm::ivec3(x, y, z);
            result.prevPos = prevPos;
            result.distance = dist;
            result.normal = prevPos - result.blockPos;
            return result;
        }

        prevPos = glm::ivec3(x, y, z);

        // Step to next voxel
        if (tMaxX < tMaxY) {
            if (tMaxX < tMaxZ) {
                x += stepX;
                dist = tMaxX;
                tMaxX += tDeltaX;
            } else {
                z += stepZ;
                dist = tMaxZ;
                tMaxZ += tDeltaZ;
            }
        } else {
            if (tMaxY < tMaxZ) {
                y += stepY;
                dist = tMaxY;
                tMaxY += tDeltaY;
            } else {
                z += stepZ;
                dist = tMaxZ;
                tMaxZ += tDeltaZ;
            }
        }
    }

    return result;
}
