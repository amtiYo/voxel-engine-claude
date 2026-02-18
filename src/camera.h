#pragma once
#include <glm/glm.hpp>

class Camera {
public:
    glm::vec3 position{0.0f, 80.0f, 0.0f};
    float yaw = -90.0f;
    float pitch = 0.0f;
    float fov = 70.0f;
    float speed = 8.0f;
    float sensitivity = 0.1f;

    glm::vec3 front{0.0f, 0.0f, -1.0f};
    glm::vec3 up{0.0f, 1.0f, 0.0f};
    glm::vec3 right{1.0f, 0.0f, 0.0f};

    void processMouseMovement(float dx, float dy);
    void updateVectors();
    glm::mat4 getViewMatrix() const;
    glm::mat4 getProjectionMatrix(float aspect) const;
};
