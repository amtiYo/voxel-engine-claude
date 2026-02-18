#version 330 core
in vec2 vTexCoord;
in float vAO;
in float vLight;
in float vFogDist;

uniform sampler2D uAtlas;
uniform vec3 uSkyColor;
uniform float uFogStart;
uniform float uFogEnd;

out vec4 FragColor;

void main() {
    vec4 tex = texture(uAtlas, vTexCoord);
    if (tex.a < 0.1) discard;

    float light = vLight * (0.4 + 0.6 * vAO);
    vec3 color = tex.rgb * light;

    float fog = clamp((vFogDist - uFogStart) / (uFogEnd - uFogStart), 0.0, 1.0);
    color = mix(color, uSkyColor, fog);

    FragColor = vec4(color, 1.0);
}
