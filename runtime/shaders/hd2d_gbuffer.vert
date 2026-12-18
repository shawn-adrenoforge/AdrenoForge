#version 460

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
    mat4 invViewProj;
    vec4 cameraPosAndTime;
    vec4 ambientColor;
    vec4 fogColorAndDensity;
    vec4 dirLightDir;
    vec4 dirLightColor;
    vec4 themeParams;
    uvec4 lightCountAndPad;
    PointLight lights[128];
} uScene;

layout(location = 0) out vec3 outWorldPos;
layout(location = 1) out mediump vec3 outNormal;
layout(location = 2) out mediump vec2 outUV;
layout(location = 3) out mediump vec4 outColorRough;
layout(location = 4) out mediump vec4 outEmissionMat;

void main() {
    outWorldPos = inPos;
    outNormal = normalize(inNormal);
    outUV = inUV;
    outColorRough = inColorRough;
    outEmissionMat = inEmissionMat;
    gl_Position = uScene.viewProj * vec4(inPos, 1.0);
}
