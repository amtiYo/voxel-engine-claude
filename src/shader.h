#pragma once
#include <glad/gl.h>
#include <glm/glm.hpp>
#include <string>

class Shader {
public:
    GLuint program = 0;

    Shader() = default;
    bool load(const std::string& vertPath, const std::string& fragPath);
    void use() const;
    void setMat4(const char* name, const glm::mat4& m) const;
    void setVec3(const char* name, const glm::vec3& v) const;
    void setFloat(const char* name, float v) const;
    void setInt(const char* name, int v) const;
    ~Shader();

private:
    GLuint compile(const std::string& path, GLenum type);
};
