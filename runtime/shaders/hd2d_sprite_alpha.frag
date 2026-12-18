#version 460
#extension GL_EXT_shader_explicit_arithmetic_types_float16 : require
// Adreno 740 Alpha-Tested HD-2D Pixel Sprite Shader (isolated from Opaque 3D so LRZ stays ON for 95% of pixels!)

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
    uvec4 lightCountAndPad;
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
    vec2 p = floor(vec2(inUV) * 24.0) / 24.0;
    vec2 c = p - vec2(0.5, 0.5);
    bool isBoss = inEmissionMat.w > 2.5;

    bool head = length((p - vec2(0.5, 0.22)) * vec2(1.4, 1.1)) < (isBoss ? 0.16 : 0.12);
    bool torso = abs(p.x - 0.5) < (isBoss ? 0.24 : 0.16) && p.y >= 0.30 && p.y <= 0.72;
    bool cloak = abs(p.x - 0.5) < (0.14 + (p.y - 0.30) * 0.45) && p.y >= 0.35 && p.y <= 0.88;
    bool legs = (abs(p.x - 0.42) < 0.06 || abs(p.x - 0.58) < 0.06) && p.y >= 0.70 && p.y <= 0.96;
    bool blade = (!isBoss && p.x > 0.58 && p.x < 0.94 && abs((p.y - 0.58) + (p.x - 0.62) * 0.75) < 0.045) ||
                 ( isBoss && p.x < 0.36 && p.x > 0.04 && abs((p.y - 0.52) - (0.34 - p.x) * 0.6) < 0.055);
    bool horns = isBoss && abs(p.x - 0.5) > 0.10 && abs(p.x - 0.5) < 0.24 && p.y > 0.06 && p.y < 0.22;
    if (!(head || torso || cloak || legs || blade || horns)) discard;

    float checker = mod(floor(float(inUV.x) * 24.0) + floor(float(inUV.y) * 24.0), 2.0);
    f16vec3 albedo = mix(f16vec3(0.16, 0.18, 0.24), f16vec3(inColorRough.rgb), float16_t(0.55 + 0.15 * checker));
    if (torso && !head) albedo *= float16_t(0.85);
    f16vec3 N = f16vec3(normalize(vec3(c.x * 1.4, -c.y * 0.8 + 0.25, 0.88)));

    vec3 em = vec3(0.0);
    bool eyes = (abs(p.x - 0.45) < 0.035 || abs(p.x - 0.55) < 0.035) && abs(p.y - 0.21) < 0.03;
    if (eyes) em = inColorRough.rgb * 3.2;
    if (blade) { albedo = f16vec3(0.95); em = inColorRough.rgb * (isBoss ? 2.8 : 3.4); }

    f16vec3 V = f16vec3(normalize(uScene.cameraPosAndTime.xyz - inWorldPos));
    f16vec3 Ldir = f16vec3(normalize(-uScene.dirLightDir.xyz));
    float16_t ndotl = max(dot(N, Ldir), float16_t(0.0));
    f16vec3 lit = albedo * (f16vec3(uScene.ambientColor.rgb) + f16vec3(uScene.dirLightColor.rgb) * ndotl * float16_t(0.80));

    uint tilesX = max(uScene.lightCountAndPad.y, 1u);
    uint tilesY = max(uScene.lightCountAndPad.z, 1u);
    uint tx = min(uint(gl_FragCoord.x) >> 6u, tilesX - 1u);
    uint ty = min(uint(gl_FragCoord.y) >> 6u, tilesY - 1u);
    uint tileIdx = ty * tilesX + tx;
    uint count = min(tiles[tileIdx].count, 31u);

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
            float16_t diff = max(dot(N, L), float16_t(0.12));
            f16vec3 lcol = f16vec3(uScene.lights[i].colorIntensity.rgb) * float16_t(uScene.lights[i].colorIntensity.w);
            lit += (albedo * diff) * lcol * atten;
        }
    }

    vec3 hdr = vec3(lit) + em * uScene.themeParams.w;
    vec3 finalCol = aces_tonemap(hdr);
    outColor = vec4(pow(finalCol, vec3(1.0 / 2.2)), 1.0);
}
