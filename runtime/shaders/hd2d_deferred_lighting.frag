#version 460
#extension GL_EXT_shader_explicit_arithmetic_types_float16 : require
// Adreno 740 Subpass 1: GMEM subpassLoad() + 64x64 Tiled Light Culling + True FP16 ALU
// Evaluates ONLY the culled lights intersecting this 64x64 hardware tile!

layout(input_attachment_index = 0, set = 0, binding = 0) uniform mediump subpassInput inAlbedoMat;
layout(input_attachment_index = 1, set = 0, binding = 1) uniform mediump subpassInput inNormalRough;
layout(input_attachment_index = 2, set = 0, binding = 2) uniform subpassInput inEmissionDepth;

struct PointLight {
    vec4 posRadius;
    vec4 colorIntensity;
};

layout(std140, set = 0, binding = 3) uniform SceneUBO {
    mat4 viewProj;
    mat4 invViewProj;
    vec4 cameraPosAndTime;
    vec4 ambientColor;
    vec4 fogColorAndDensity;
    vec4 dirLightDir;
    vec4 dirLightColor;
    vec4 themeParams;
    uvec4 lightCountAndPad; // x=lightCount, y=tilesX, z=tilesY, w=useTiledCulling
    PointLight lights[128];
} uScene;

struct TileLightList {
    uint count;
    uint indices[31];
};

layout(std430, set = 0, binding = 4) readonly buffer TileLightBuffer {
    TileLightList tiles[];
};

layout(location = 0) in mediump vec2 inUV;
layout(location = 0) out mediump vec4 outColor;

vec3 aces_tonemap(vec3 x) {
    x = clamp(x, 0.0, 16.0);
    const float a = 2.51;
    const float b = 0.03;
    const float c = 2.43;
    const float d = 0.59;
    const float e = 0.14;
    return clamp((x * (a * x + b)) / (x * (c * x + d) + e), 0.0, 1.0);
}

void main() {
    f16vec4 albM = f16vec4(subpassLoad(inAlbedoMat));
    f16vec4 nrmR = f16vec4(subpassLoad(inNormalRough));
    vec4 emD = subpassLoad(inEmissionDepth);

    float depth = emD.a;
    if (depth >= 0.9999 || depth <= 0.00001) {
        vec3 skyTop = uScene.ambientColor.rgb * 0.75;
        vec3 skyBot = uScene.fogColorAndDensity.rgb * 1.45;
        vec3 sky = mix(skyTop, skyBot, clamp(float(inUV.y) * 1.15, 0.0, 1.0));
        float moon = smoothstep(0.15, 0.02, length(vec2(inUV) - vec2(0.76, 0.18)));
        sky += uScene.dirLightColor.rgb * moon * 0.95;
        outColor = vec4(pow(aces_tonemap(sky), vec3(1.0 / 2.2)), 1.0);
        return;
    }

    vec4 ndc = vec4(vec2(inUV) * 2.0 - 1.0, depth, 1.0);
    vec4 worldH = uScene.invViewProj * ndc;
    vec3 worldPos = worldH.xyz / max(abs(worldH.w), 1e-4);

    f16vec3 N = normalize(nrmR.rgb * float16_t(2.0) - float16_t(1.0));
    float16_t rough = clamp(nrmR.a, float16_t(0.06), float16_t(1.0));
    f16vec3 V = f16vec3(normalize(uScene.cameraPosAndTime.xyz - worldPos));
    f16vec3 albedo = albM.rgb;

    f16vec3 Ldir = f16vec3(normalize(-uScene.dirLightDir.xyz));
    float16_t ndotl = max(dot(N, Ldir), float16_t(0.0));
    f16vec3 lit = albedo * (f16vec3(uScene.ambientColor.rgb) + f16vec3(uScene.dirLightColor.rgb) * ndotl * float16_t(0.75));

    // Fetch culled light list for this 64x64 tile (typically 4-14 lights instead of 96-112!)
    uint tilesX = max(uScene.lightCountAndPad.y, 1u);
    uint tx = min(uint(gl_FragCoord.x) >> 6u, tilesX - 1u);
    uint ty = min(uint(gl_FragCoord.y) >> 6u, max(uScene.lightCountAndPad.z, 1u) - 1u);
    uint tileIdx = ty * tilesX + tx;
    uint count = min(tiles[tileIdx].count, 31u);

    float16_t specWeight = (float16_t(1.10) - rough) * float16_t(0.38);
    for (uint k = 0u; k < count; ++k) {
        uint i = tiles[tileIdx].indices[k];
        vec3 Lvec = uScene.lights[i].posRadius.xyz - worldPos;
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

    vec3 hdr = vec3(lit) + emD.rgb * uScene.themeParams.w;

    float camDist = length(uScene.cameraPosAndTime.xyz - worldPos);
    float heightFade = exp(-max(worldPos.y, 0.0) * 0.25);
    float fogAmt = 1.0 - exp(-camDist * uScene.fogColorAndDensity.w * (0.60 + 0.65 * heightFade));
    hdr = mix(hdr, uScene.fogColorAndDensity.rgb * 1.15, clamp(fogAmt, 0.0, 0.78));

    float vig = 1.0 - dot(vec2(inUV) - 0.5, vec2(inUV) - 0.5) * 0.48;
    vec3 finalCol = aces_tonemap(hdr * vig);
    outColor = vec4(pow(finalCol, vec3(1.0 / 2.2)), 1.0);
}
