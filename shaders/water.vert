#version 330 core
layout(location = 0) in vec3 aPos;
layout(location = 1) in vec2 aTexCoord;
layout(location = 2) in float aAO;
layout(location = 3) in float aLight;

uniform mat4 uMVP;
uniform vec3 uCameraPos;
uniform float uTime;

out vec2 vTexCoord;
out float vAO;
out float vLight;
out float vFogDist;

void main() {
    vec3 pos = aPos;
    // Subtle wave animation on water surface (only top faces)
    pos.y += sin(uTime * 1.5 + pos.x * 1.2 + pos.z * 0.8) * 0.04;
    pos.y += cos(uTime * 1.0 + pos.z * 1.5) * 0.03;

    gl_Position = uMVP * vec4(pos, 1.0);
    vTexCoord = aTexCoord;
    vAO = aAO;
    vLight = aLight;
    vFogDist = distance(pos, uCameraPos);
}
