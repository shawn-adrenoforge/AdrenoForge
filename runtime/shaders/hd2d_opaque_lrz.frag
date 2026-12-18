#version 460
#extension GL_EXT_shader_explicit_arithmetic_types_float16 : require
// Adreno 740 Opaque 3D Diorama Forward+ Shader:
// ZERO discard + layout(early_fragment_tests) in + VK_CULL_MODE_BACK_BIT
// => Keeps Adreno 740 hardware LRZ (Low-Resolution Z / Early-Z) 100% active!

layout(early_fragment_tests) in;

layout(location = 0) in vec3 inWorldPos;
layout(location = 1) in mediump vec3 inNormal;
layout(location = 2) in mediump vec2 inUV;
layout(location = 3) in mediump vec4 inColorRough;
layout(location = 4) in mediump vec4 inEmissionMat;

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
    uvec4 lightCountAndPad; // x=lightCount, y=tilesX, z=tilesY, w=screenWidth
    PointLight lights[128];
} uScene;

struct TileLightList {
    uint count;
    uint indices[31];
};

layout(std430, set = 0, binding = 1) readonly buffer TileLightBuffer {
    TileLightList tiles[];
};

layout(location = 0) out mediump vec4 outColor;

vec3 aces_tonemap(vec3 x) {
    x = clamp(x, 0.0, 16.0);
    return clamp((x * (2.51 * x + 0.03)) / (x * (2.43 * x + 0.59) + 0.14), 0.0, 1.0);
}

void main() {
    f16vec3 albedo = f16vec3(inColorRough.rgb);
    float16_t rough = float16_t(inColorRough.a);
    f16vec3 N = f16vec3(normalize(inNormal));
    vec3 em = inEmissionMat.rgb;
    float matType = inEmissionMat.w;
    float time = uScene.cameraPosAndTime.w;

    if (matType > 0.5 && matType < 1.5) {
        // Reflective water ripples
        float w1 = sin(inWorldPos.x * 2.8 + time * 2.4) * cos(inWorldPos.z * 3.5 - time * 1.8);
        float w2 = sin((inWorldPos.x - inWorldPos.z) * 5.2 + time * 3.6);
        N = f16vec3(normalize(vec3((w1 + w2) * 0.07, 1.0, (w1 - w2) * 0.09)));
        rough = float16_t(0.05);
    } else if (matType < 0.5) {
        // Modular 3D diorama floor tiles with puddle specular variation
        vec2 tileUV = fract(vec2(inUV));
        float edge = min(min(tileUV.x, 1.0 - tileUV.x), min(tileUV.y, 1.0 - tileUV.y));
        float grout = smoothstep(0.0, 0.045, edge);
        float puddle = smoothstep(0.35, 0.72, sin(inWorldPos.x * 0.65) * cos(inWorldPos.z * 0.85) * 0.5 + 0.5);
        albedo *= float16_t(0.68 + 0.32 * grout);
        rough = float16_t(mix(float(rough), 0.07, puddle * 0.75));
        if (grout < 0.5) N = normalize(N + f16vec3(0.18, 0.0, 0.18));
    } else {
        // 3D Architecture & skyline windows
        float bands = step(0.15, fract(inWorldPos.y * 1.8));
        albedo *= float16_t(0.85 + 0.15 * bands);
        if (uScene.themeParams.x < 0.5 && inWorldPos.z < -7.0 && length(em) < 0.01) {
            vec2 win = fract(vec2(inWorldPos.x * 1.6, inWorldPos.y * 1.4));
            float hash = fract(sin(dot(floor(vec2(inWorldPos.x * 1.6, inWorldPos.y * 1.4)), vec2(12.9898, 78.233))) * 43758.5453);
            if (win.x > 0.25 && win.x < 0.75 && win.y > 0.30 && win.y < 0.72 && hash > 0.62) {
                em = mix(vec3(0.08, 0.9, 1.0), vec3(1.0, 0.22, 0.65), step(0.82, hash)) * 1.3;
            }
        }
    }

    f16vec3 V = f16vec3(normalize(uScene.cameraPosAndTime.xyz - inWorldPos));
    f16vec3 Ldir = f16vec3(normalize(-uScene.dirLightDir.xyz));
    float16_t ndotl = max(dot(N, Ldir), float16_t(0.0));
    f16vec3 lit = albedo * (f16vec3(uScene.ambientColor.rgb) + f16vec3(uScene.dirLightColor.rgb) * ndotl * float16_t(0.75));

    // Read 64x64 Compute Tiled Light List
    uint tilesX = max(uScene.lightCountAndPad.y, 1u);
    uint tilesY = max(uScene.lightCountAndPad.z, 1u);
    uint tx = min(uint(gl_FragCoord.x) >> 6u, tilesX - 1u);
    uint ty = min(uint(gl_FragCoord.y) >> 6u, tilesY - 1u);
    uint tileIdx = ty * tilesX + tx;
    uint count = min(tiles[tileIdx].count, 31u);

    float16_t specWeight = (float16_t(1.10) - rough) * float16_t(0.38);
    for (uint k = 0u; k < count; ++k) {
        uint i = tiles[tileIdx].indices[k];
        vec3 Lvec = uScene.lights[i].posRadius.xyz - inWorldPos;
        float distSq = dot(Lvec, Lvec);
        float radius = uScene.lights[i].posRadius.w;
        float rSq = radius * radius;
        if (distSq < rSq) {
            float16_t atten = float16_t(1.0 - distSq / rSq);
            atten *= atten;
            f16vec3 L = f16vec3(Lvec * inversesqrt(max(distSq, 0.04)));
            f16vec3 H = normalize(L + V);
            float16_t diff = max(dot(N, L), float16_t(0.08));
            float16_t nh = max(dot(N, H), float16_t(0.0));
            float16_t nh2 = nh * nh;
            float16_t nh4 = nh2 * nh2;
            float16_t spec = (nh4 * nh4) * specWeight;
            f16vec3 lcol = f16vec3(uScene.lights[i].colorIntensity.rgb) * float16_t(uScene.lights[i].colorIntensity.w);
            lit += (albedo * diff + f16vec3(spec)) * lcol * atten;
        }
    }

    vec3 hdr = vec3(lit) + em * uScene.themeParams.w;
    float camDist = length(uScene.cameraPosAndTime.xyz - inWorldPos);
    float heightFade = exp(-max(inWorldPos.y, 0.0) * 0.25);
    float fogAmt = 1.0 - exp(-camDist * uScene.fogColorAndDensity.w * (0.60 + 0.65 * heightFade));
    hdr = mix(hdr, uScene.fogColorAndDensity.rgb * 1.15, clamp(fogAmt, 0.0, 0.78));

    vec2 screenSize = vec2(float(tilesX * 64u), float(tilesY * 64u));
    vec2 screenUV = clamp(gl_FragCoord.xy / max(screenSize, vec2(1.0)), 0.0, 1.0);
    float vig = 1.0 - dot(screenUV - 0.5, screenUV - 0.5) * 0.45;
    vec3 finalCol = aces_tonemap(hdr * vig);
    outColor = vec4(pow(finalCol, vec3(1.0 / 2.2)), 1.0);
}
