#version 330 core
layout(location = 0) in vec3 aPos;
layout(location = 1) in vec2 aTexCoord;
layout(location = 2) in float aAO;
layout(location = 3) in float aLight;

uniform mat4 uMVP;
uniform vec3 uCameraPos;

out vec2 vTexCoord;
out float vAO;
out float vLight;
out float vFogDist;

void main() {
    gl_Position = uMVP * vec4(aPos, 1.0);
    vTexCoord = aTexCoord;
    vAO = aAO;
    vLight = aLight;
    vFogDist = distance(aPos, uCameraPos);
}
