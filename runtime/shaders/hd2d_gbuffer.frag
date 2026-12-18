#version 460
// Adreno 740 Subpass 0: Procedural HD-2D Diorama Tiles, Water Ripples & Crisp Pixel-Art Sprites
// Writes FP16 Transient G-Buffer entirely into on-chip GMEM (STORE_OP_DONT_CARE).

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

layout(location = 0) out mediump vec4 outAlbedoMat;
layout(location = 1) out mediump vec4 outNormalRough;
layout(location = 2) out vec4 outEmissionDepth;

void main() {
    mediump vec3 albedo = inColorRough.rgb;
    mediump float rough = inColorRough.a;
    mediump vec3 N = normalize(inNormal);
    mediump vec3 em = inEmissionMat.rgb;
    mediump float matType = inEmissionMat.w;
    float time = uScene.cameraPosAndTime.w;

    if (matType > 1.5 && matType < 3.5) {
        // Crisp 24x24 pixel-art HD-2D Hero (matType=2) or Boss (matType=3) silhouette + normal bevel + glowing weapon/eyes
        vec2 p = floor(inUV * 24.0) / 24.0;
        vec2 c = p - vec2(0.5, 0.5);
        bool isBoss = matType > 2.5;

        // Silhouette shape: cloak/armor body + head + legs + weapon slash arc
        bool head = length((p - vec2(0.5, 0.22)) * vec2(1.4, 1.1)) < (isBoss ? 0.16 : 0.12);
        bool torso = abs(p.x - 0.5) < (isBoss ? 0.24 : 0.16) && p.y >= 0.30 && p.y <= 0.72;
        bool cloak = abs(p.x - 0.5) < (0.14 + (p.y - 0.30) * 0.45) && p.y >= 0.35 && p.y <= 0.88;
        bool legs = (abs(p.x - 0.42) < 0.06 || abs(p.x - 0.58) < 0.06) && p.y >= 0.70 && p.y <= 0.96;
        bool blade = (!isBoss && p.x > 0.58 && p.x < 0.94 && abs((p.y - 0.58) + (p.x - 0.62) * 0.75) < 0.045) ||
                     ( isBoss && p.x < 0.36 && p.x > 0.04 && abs((p.y - 0.52) - (0.34 - p.x) * 0.6) < 0.055);
        bool horns = isBoss && abs(p.x - 0.5) > 0.10 && abs(p.x - 0.5) < 0.24 && p.y > 0.06 && p.y < 0.22;

        if (!(head || torso || cloak || legs || blade || horns)) {
            discard;
        }

        // Pixelated shading & tangent-space normal bevel so Adreno point lights wrap around pixel characters
        float checker = mod(floor(inUV.x * 24.0) + floor(inUV.y * 24.0), 2.0);
        albedo = mix(vec3(0.16, 0.18, 0.24), albedo, 0.55 + 0.15 * checker);
        if (torso && !head) albedo *= 0.85;
        N = normalize(vec3(c.x * 1.4, -c.y * 0.8 + 0.25, 0.88));
        rough = 0.28;

        // Glowing eyes & energy weapon
        bool eyes = (abs(p.x - 0.45) < 0.035 || abs(p.x - 0.55) < 0.035) && abs(p.y - 0.21) < 0.03;
        if (eyes) {
            em = inColorRough.rgb * 3.2;
        }
        if (blade) {
            albedo = vec3(0.95);
            em = inColorRough.rgb * (isBoss ? 2.8 : 3.4);
        }
    } else if (matType > 0.5 && matType < 1.5) {
        // Animated reflective water plane (ripples perturb normal for dramatic neon/lantern specular streaks)
        float w1 = sin(inWorldPos.x * 2.8 + time * 2.4) * cos(inWorldPos.z * 3.5 - time * 1.8);
        float w2 = sin((inWorldPos.x - inWorldPos.z) * 5.2 + time * 3.6);
        N = normalize(vec3((w1 + w2) * 0.07, 1.0, (w1 - w2) * 0.09));
        rough = 0.05;
    } else if (matType < 0.5) {
        // Modular 3D diorama floor tiles: subtle pixel stone grout & puddle wetness variation
        vec2 tileUV = fract(inUV);
        float edge = min(min(tileUV.x, 1.0 - tileUV.x), min(tileUV.y, 1.0 - tileUV.y));
        float grout = smoothstep(0.0, 0.045, edge);
        float puddle = smoothstep(0.35, 0.72, sin(inWorldPos.x * 0.65) * cos(inWorldPos.z * 0.85) * 0.5 + 0.5);
        albedo *= (0.68 + 0.32 * grout);
        rough = mix(rough, 0.07, puddle * 0.75);
        if (grout < 0.5) {
            N = normalize(N + vec3(0.18, 0.0, 0.18));
        }
    } else {
        // Architectural 3D props: subtle pixel-window/wood grain variation
        float bands = step(0.15, fract(inWorldPos.y * 1.8));
        albedo *= (0.85 + 0.15 * bands);
        // Subtle glowing cyberpunk windows on dark background towers
        if (uScene.themeParams.x < 0.5 && inWorldPos.z < -7.0 && length(em) < 0.01) {
            vec2 win = fract(vec2(inWorldPos.x * 1.6, inWorldPos.y * 1.4));
            float hash = fract(sin(dot(floor(vec2(inWorldPos.x * 1.6, inWorldPos.y * 1.4)), vec2(12.9898, 78.233))) * 43758.5453);
            if (win.x > 0.25 && win.x < 0.75 && win.y > 0.30 && win.y < 0.72 && hash > 0.62) {
                em = mix(vec3(0.08, 0.9, 1.0), vec3(1.0, 0.22, 0.65), step(0.82, hash)) * 1.3;
            }
        }
    }

    outAlbedoMat = vec4(albedo, matType / 5.0);
    outNormalRough = vec4(N * 0.5 + 0.5, rough);
    outEmissionDepth = vec4(em, gl_FragCoord.z);
}
