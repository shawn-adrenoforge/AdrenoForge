#version 460
// Adreno 740 Pass 1: 2048x2048 Depth-Only Directional Shadow Map Vertex Shader
// Uses uScene.invViewProj as the light-space orthographic ViewProj matrix.

layout(location = 0) in vec3 inPos;
layout(location = 1) in vec3 inNormal;
layout(location = 2) in vec2 inUV;
layout(location = 3) in vec4 inColorRough;
layout(location = 4) in vec4 inEmissionMat;

struct PointLight {
    vec4 posRadius;
    vec4 colorIntensity;
};

layout(std140, set = 0, binding = 0) uniform SceneUBO {
    mat4 viewProj;
    mat4 lightViewProj;
    vec4 cameraPosAndTime;
    vec4 ambientColor;
    vec4 fogColorAndDensity;
    vec4 dirLightDir;
    vec4 dirLightColor;
    vec4 themeParams;
    uvec4 lightCountAndPad;
    PointLight lights[128];
} uScene;

void main() {
    gl_Position = uScene.lightViewProj * vec4(inPos, 1.0);
}
