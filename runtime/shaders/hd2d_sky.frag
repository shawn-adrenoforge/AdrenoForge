#version 460
// Sky + Moon gradient background quad rendered in Forward+ 4x MSAA GMEM RenderPass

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

layout(location = 0) in mediump vec2 inUV;
layout(location = 0) out mediump vec4 outColor;

vec3 aces_tonemap(vec3 x) {
    x = clamp(x, 0.0, 16.0);
    return clamp((x * (2.51 * x + 0.03)) / (x * (2.43 * x + 0.59) + 0.14), 0.0, 1.0);
}

void main() {
    vec2 uv = vec2(inUV);
    float rot = uScene.dirLightDir.w;
    if (rot > 0.5 && rot < 1.5) {
        uv = vec2(inUV.y, 1.0 - inUV.x);
    } else if (rot > 1.5 && rot < 2.5) {
        uv = vec2(1.0 - inUV.x, 1.0 - inUV.y);
    } else if (rot > 2.5) {
        uv = vec2(1.0 - inUV.y, inUV.x);
    }
    vec3 skyTop = uScene.ambientColor.rgb * 0.75;
    vec3 skyBot = uScene.fogColorAndDensity.rgb * 1.45;
    vec3 sky = mix(skyTop, skyBot, clamp(uv.y * 1.15, 0.0, 1.0));
    float moon = smoothstep(0.15, 0.02, length(uv - vec2(0.76, 0.18)));
    sky += uScene.dirLightColor.rgb * moon * 0.95;
    outColor = vec4(pow(aces_tonemap(sky), vec3(1.0 / 2.2)), 1.0);
}
